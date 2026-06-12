# Step 3.6 조명, 카메라, 바닥 충돌 품질 개선 보고서

## 목표

이번 단계에서는 사용자가 지적한 다음 문제를 실제 코드와 실행 캡처를 기준으로 개선했다.

1. 스포트라이트 조명 경계가 너무 날카로움
2. 바닥 라이트가 라이트나 fog처럼 보이지 않음
3. `Q`, `E`를 누르면 camera가 위/아래로 움직이는 기능 필요
4. 바닥이 너무 검어서 잘 보이지 않음
5. cloth가 바닥과 접촉할 때 구겨지는 모습이 자연스럽지 않음

## 구현 요약

### 1. Camera Q/E vertical movement

`CameraMovement`에 `Up`, `Down`을 추가하고, `processInput()`에서 다음 키를 연결했다.

```text
E: world up 방향 이동
Q: world down 방향 이동
```

local camera up이 아니라 world up을 사용한 이유는 stage/floor/cloth 관찰에서 수직 이동 방향이 항상 예측 가능해야 하기 때문이다.

### 2. Spotlight soft edge

기존 spotlight는 `smoothstep(outer, inner, theta)`만 사용했다. 이번 단계에서는 다음을 추가했다.

- inner cutoff: `14` degrees
- outer cutoff: `58` degrees
- `uSpotEdgePower`
- 기본값: `1.65`

shader에서는 다음처럼 계산한다.

```glsl
float rawCone = smoothstep(uSpotOuterCutoff, uSpotInnerCutoff, theta);
float cone = pow(clamp(rawCone, 0.0, 1.0), max(uSpotEdgePower, 0.05));
```

outer cutoff를 크게 넓혀 spotlight 경계가 넓은 구간에서 사라지게 했고, edge power를 UI에서 조절할 수 있게 했다.

### 3. Fake volumetric fog 개선

기존 light cone은 side shell cone이라 큰 반투명 면처럼 보였다. 이번 단계에서는 `StageRenderer::buildLightCone()`을 수정해 spotlight axis에 수직인 slice fan을 여러 장 쌓는 방식으로 바꿨다.

최종값:

```text
slices = 64
segments = 48
cone alpha = 0.014
cone intensity = 1.45
```

이 방식은 실제 volumetric ray marching은 아니지만, 원뿔 내부에 여러 장의 얇은 투명 단면을 더해 fog volume처럼 보이게 한다.

### 4. 바닥 색 개선

기존 floor color는 거의 검은색이었다.

기존:

```cpp
vec3(0.025, 0.028, 0.036)
```

변경:

```cpp
vec3(0.130, 0.145, 0.165)
```

또한 `stage.frag`의 ambient 항을 `0.20`에서 `0.40`으로 올렸다. 이 변경으로 stage floor가 완전히 검은 덩어리가 아니라 어두운 무대 바닥으로 보인다.

### 5. Floor collision 접촉 개선

기존 floor collision은 constraint solve 이후 particle y만 hard clamp했다.

문제:

- constraint가 floor collision에 한 프레임 늦게 반응할 수 있다.
- contact particle의 vertical velocity 처리가 단순해 접촉부가 갑자기 접히거나 붙는 느낌이 생길 수 있다.

변경:

- `solveConstraints()`의 각 iteration 내부에서 `solveCollisions()`를 호출한다.
- constraint solve 후 별도 `solveCollisions()` 중복 호출은 제거했다.
- floor contact 시 `previousPosition`을 보정해 vertical motion과 tangential friction을 제어한다.

최종값:

```text
floorFriction = 0.42
floorRestitution = 0.08
floorHeight = -1.09
collisionOffset = 0.015
```

`floorHeight + collisionOffset = -1.075`이므로, stage floor mesh y=`-1.085`보다 약 `0.01` 위에서 collision이 일어난다. 완전히 같은 높이로 맞추면 z-fighting 위험이 있어 약간의 여유를 남겼다.

## 시도와 실패 기록

### 1차 실행 캡처

파일:

```text
docs/captures/step3_6_first_capture_slice_banding.png
```

관찰:

- floor는 이전보다 보였다.
- spotlight edge는 넓어졌다.
- 그러나 volumetric cone slice가 층처럼 보였다.

원인:

- slice 수가 `34`개였고, alpha가 `0.024`라 각 단면이 시각적으로 구분되었다.

수정:

- slice 수를 `64`로 늘렸다.
- alpha를 `0.014`로 낮췄다.
- intensity를 `1.45`로 올려 전체 밝기는 유지했다.

### Claude opus 1차 리뷰

Claude가 지적한 핵심 문제:

1. floor collision에서 `previousPosition.y = minimumHeight`를 직접 넣으면 수직 속도가 죽어 천이 바닥에 달라붙을 수 있음
2. constraint 내부 collision과 외부 collision이 중복 호출됨
3. slice banding이 아직 보임
4. 바닥이 아직 어두움
5. spotlight edge power 해석을 더 명확히 튜닝할 필요가 있음

반영:

- 외부 `solveCollisions()` 중복 호출 제거
- `floorRestitution = 0.08` 추가
- `floorFriction = 0.42`로 조정
- floor color와 ambient 상향
- spotlight cutoff와 edge power 재조정
- slice 수 증가 및 alpha 감소

### Claude opus 최종 리뷰

최종 리뷰에서는 커밋 가능 판정을 받았다.

추가 지적:

- floor mesh y와 collision plane 사이에 약간의 높이 차이가 있었다.

반영:

- `floorHeight_`를 `-1.05`에서 `-1.09`로 변경했다.
- collision plane이 floor mesh보다 약 `0.01` 위에 오도록 맞췄다.

## 최종 캡처

파일:

```text
docs/captures/step3_6_quality_fix_final_capture.png
```

관찰:

- floor가 이전보다 확실히 보인다.
- spotlight 경계가 더 넓게 퍼진다.
- fake volumetric fog가 단순 shell cone보다 풍부하게 보인다.
- cloth가 floor에 닿을 때 hard clamp만 적용한 이전보다 접촉 반응이 완화된다.
- 단, self-collision이 없으므로 바닥 근처의 모든 주름을 물리적으로 완벽하게 처리하지는 않는다.

## 검증

빌드:

```text
Debug|x64 build success
warnings: 0
errors: 0
```

실행:

- Computer Use로 window capture 수행
- 직접 실행 시 Computer Use `launch_app`은 working directory 문제로 창 탐색에 실패했다.
- shader 상대 경로 때문에 `x64/Debug`를 working directory로 지정해 실행했고, 이후 Computer Use로 정상 캡처했다.

## 남은 한계

- fake volumetric fog는 slice mesh approximation이다.
- 실제 volumetric ray marching은 구현하지 않았다.
- cloth self-collision은 없다.
- floor collision은 particle-plane collision이므로, 완전한 천 접촉/마찰 모델은 아니다.

