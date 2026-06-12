# Step 3.6 조명, 카메라, 바닥 충돌 품질 개선 계획

## 목표

실행 화면 기준으로 다음 문제를 개선한다.

1. 스포트라이트 조명 경계가 너무 날카로운 문제
2. 바닥 라이트가 실제 조명이나 volumetric fog처럼 보이지 않는 문제
3. `Q`, `E` 키로 camera를 위/아래 이동할 수 없는 문제
4. 바닥이 너무 검어서 stage plane이 잘 보이지 않는 문제
5. cloth가 바닥에 닿을 때 접촉부가 자연스럽지 않게 구겨지는 문제

이번 단계는 완전한 물리 기반 volumetric fog나 상용 cloth collision을 구현하는 것이 아니라, 기말 프로젝트 범위 안에서 발표 화면의 품질을 확실히 높이는 것을 목표로 한다.

## 구현 계획

### 1. 스포트라이트 경계 완화

현재 `stage.frag`는 `smoothstep(outer, inner, theta)`만 사용한다. 이 자체는 soft edge이지만, inner/outer cutoff 차이와 후속 조명 강도 때문에 화면에서는 경계가 여전히 날카롭게 보인다.

수정 방향:

- spotlight outer cone을 더 넓게 설정한다.
- shader에 `uSpotEdgePower`를 추가한다.
- `pow(rawCone, uSpotEdgePower)`를 사용해 edge falloff를 조절한다.
- 기본값은 `0.65`로 두어 `rawCone`의 낮은 값도 조금 더 살아나게 한다.

### 2. Volumetric fog처럼 보이는 light volume 개선

현재 light cone은 side shell triangle 중심이라 큰 투명 면처럼 보일 수 있다. 실제 fog ray marching은 제외하되, cone 내부에 여러 개의 cross-section slice를 추가해 빛 기둥 내부가 채워진 것처럼 보이게 한다.

수정 방향:

- `StageRenderer::buildLightCone()`을 side shell 중심에서 cone slice stack 중심으로 개선한다.
- spotlight axis에 수직인 원형 slice를 여러 장 생성한다.
- `light_cone.frag`의 height/radial/view fade는 유지한다.
- alpha는 낮게 유지하고 additive blending으로 누적한다.

예상 기본값:

```text
slice count = 18
segment count = 48
cone alpha = 0.08 ~ 0.11
cone intensity = 1.10 ~ 1.20
```

### 3. Camera Q/E 위아래 이동

`CameraMovement`에 `Up`, `Down`을 추가한다.

입력:

- `Q`: 아래로 이동
- `E`: 위로 이동

이동 기준:

- 카메라의 local up이 아니라 world up 기준으로 이동한다.
- 무대와 cloth를 관찰하는 프로젝트이므로 pitch에 따라 이동 방향이 기울어지는 것보다 world-space vertical 이동이 더 예측 가능하다.

### 4. 바닥 색 개선

현재 floor color는 거의 검은색에 가까워 stage plane 자체가 잘 보이지 않는다. 어두운 무대 분위기는 유지하되, floor surface가 보일 정도로 색을 올린다.

수정 방향:

- floor base color를 `vec3(0.025, 0.028, 0.036)`에서 더 밝은 cool gray/slate 계열로 변경한다.
- stage shader ambient 비율은 크게 올리지 않고, geometry color 자체를 올린다.

후보:

```text
floor color = vec3(0.075, 0.085, 0.100)
```

### 5. 바닥 접촉 구겨짐 완화

현재 floor collision은 particle의 y 위치만 hard clamp한다.

```cpp
if (particle.position.y < minimumHeight) {
    particle.position.y = minimumHeight;
}
```

이 방식은 constraint solve가 끝난 뒤에만 충돌을 적용하므로, 바닥에 닿은 particle 주변에서 제약 조건이 한 프레임 늦게 반응하고 접촉부가 갑자기 접힌 것처럼 보일 수 있다.

수정 방향:

- constraint iteration 내부에서도 collision projection을 수행한다.
- floor collision 시 vertical velocity가 계속 바닥으로 파고들지 않도록 `previousPosition.y`를 보정한다.
- tangential velocity는 약하게 유지해서 cloth가 바닥에 닿은 뒤 완전히 고정되지 않고 살짝 미끄러지게 한다.

예상 기본값:

```text
floor friction = 0.18
tangent retain = 0.82
```

### 6. 검증 계획

빌드:

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" `
  "C:\Sjy_Folder\ComputerGraphics\Final_project\CG_Final_Project\finalProject\finalProject\finalProject.vcxproj" `
  /p:Configuration=Debug /p:Platform=x64 /m
```

실행 확인:

- `Q`, `E`로 camera가 아래/위로 이동한다.
- floor가 검은 덩어리가 아니라 stage plane으로 보인다.
- spotlight edge가 이전보다 부드럽다.
- light cone이 단일 투명 면보다 fog volume처럼 보인다.
- cloth가 floor와 접촉할 때 hard clamp 느낌이 줄어든다.

캡처:

```text
docs/captures/step3_6_quality_fix_capture.png
```

Claude `opus` 리뷰:

- 캡처 관찰 요약과 변경 내용을 공유한다.
- 조명, fog approximation, collision response, camera input의 문제를 심각도순으로 검토받는다.
- 지적 사항 중 correctness 또는 발표 화면 품질에 직접 영향이 있는 항목은 반영한다.

## 예상 한계

- slice stack 방식은 실제 volumetric fog가 아니라 geometry 기반 approximation이다.
- floor collision은 여전히 particle-floor collision이며, cloth self-collision은 없다.
- 자연스러운 접촉 주름을 완전히 구현하려면 self-collision, friction model, substep/fixed timestep 개선이 추가로 필요하다.

