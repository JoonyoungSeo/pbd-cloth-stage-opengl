# Step 3.4 렌더링 오류 분석 보고서

## 목표

현재 장면에서 관찰된 세 가지 렌더링 문제를 분석한다.

1. 반투명 천과 fake volumetric light cone이 겹칠 때 삼각형 단위로 이상하게 보이는 문제
2. 스포트라이트가 반투명 천을 통과해도 빛이 감쇠되지 않는 문제
3. 바닥의 빛이 산란되거나 번지는 것처럼 보이지 않는 문제

이 문서는 실제 구현 전에 문제의 원인 가설, OpenGL 파이프라인상의 한계, 프로젝트 범위에 맞는 해결 방식을 정리하기 위한 문서이다.

## 현재 렌더링 파이프라인 관찰

현재 프레임의 주요 렌더 순서는 다음과 같다.

1. stage floor 렌더링
2. emissive floor strip 렌더링
3. fake volumetric light cone 렌더링
   - `glEnable(GL_BLEND)`
   - `glBlendFunc(GL_SRC_ALPHA, GL_ONE)`
   - `glDepthMask(GL_FALSE)`
4. transparent cloth 렌더링
   - `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`
   - depth write on/off UI 비교 지원
5. ImGui overlay 렌더링

이 구조는 불투명 물체와 단순 반투명 물체를 빠르게 보여주기에는 충분하지만, 여러 반투명 표면이 서로 교차하거나 겹칠 때는 정확한 합성 결과를 보장하지 않는다.

## 문제 1. 반투명 겹침 artifact

### 관찰

첨부 이미지에서는 천, light cone, emissive strip이 서로 겹치는 영역에서 다음과 같은 현상이 보인다.

- cone의 삼각형 경계가 과하게 보인다.
- 천이 cone 앞에 있는지 뒤에 있는지 화면상에서 일관되게 느껴지지 않는다.
- 일부 영역은 빛이 천을 관통해 더 밝아지는 것처럼 보이고, 일부 영역은 어두운 큰 삼각형 패치처럼 보인다.

### 예상 원인

가장 큰 원인은 반투명 물체의 draw order와 depth buffer 처리이다.

현재 light cone은 additive blending으로 먼저 그려지고, 그 뒤 cloth가 alpha blending으로 그려진다. 이 경우 두 물체의 실제 3D 깊이 관계와 상관없이 "먼저 cone, 나중 cloth"라는 고정 순서로 합성된다. 또한 cloth 자체도 여러 삼각형으로 이루어진 반투명 mesh이므로, mesh 내부 삼각형의 back-to-front 순서가 맞지 않으면 자기 자신과 겹치는 부분에서 artifact가 생긴다.

OpenGL의 일반적인 alpha blending은 순서 의존적이다.

```text
result = src * srcAlpha + dst * (1 - srcAlpha)
```

따라서 같은 fragment라도 어떤 반투명 표면을 먼저 그렸는지에 따라 결과가 달라진다.

### 고려한 해결 후보

| 후보 | 장점 | 단점 | 이번 프로젝트 적용 여부 |
| --- | --- | --- | --- |
| 완전한 OIT(Order Independent Transparency) | 가장 정확한 반투명 합성 | weighted blended OIT, per-pixel linked list 등 구현 부담이 큼 | 제외 |
| mesh triangle sorting | 구현량 대비 효과가 좋음 | 교차하는 삼각형은 완전히 해결 불가 | 적용 후보 |
| object-level sorting | 간단함 | cloth와 cone이 교차하면 부족함 | 보조 적용 |
| depth write on/off 비교 유지 | 발표용 비교에 좋음 | 문제 해결 자체는 아님 | 유지 |
| opaque pass와 transparent pass 분리 | 상태 관리가 명확함 | sorting 문제를 단독 해결하지는 못함 | 적용 |

### 선택한 방향

기말 프로젝트 범위에서는 완전한 OIT가 아니라 다음 근사 방식을 선택한다.

- 불투명 pass와 반투명 pass를 명확히 분리한다.
- cloth triangle index를 camera 기준 back-to-front로 정렬한다.
  - 정렬 키는 `dot(triangleCentroid - cameraPosition, cameraForward)`를 사용한다.
  - 단순 view-space z 값만 사용하면 camera 회전에 따라 잘못된 순서가 나올 수 있으므로 피한다.
- cloth는 필요하면 back face pass와 front face pass로 나눠 그린다.
- 목표 렌더 순서는 opaque stage 이후 sorted cloth를 먼저 합성하고, fake light cone은 additive pass로 마지막에 더한다.
- 이 방식의 한계는 문서와 발표에서 명시한다.

이 방식은 삼각형 수가 너무 많아지면 CPU sorting과 EBO 재업로드 비용이 커진다. 현재 cloth 기본 해상도는 `32 x 20` grid이고 삼각형 수는 `32 * 20 * 2 = 1280`개이므로 발표용 실시간 정렬 대상으로는 충분히 작다. 단, 해상도를 크게 올릴 경우 정렬 비용이 증가한다.

## 문제 2. 반투명 천 통과 후 빛 감쇠 없음

### 관찰

스포트라이트 cone이 천과 겹쳐도, 천 뒤쪽의 cone 또는 바닥 조명이 거의 줄어들지 않는다. 결과적으로 반투명 천이 조명을 부분적으로 흡수하거나 산란시키는 느낌이 약하다.

### 예상 원인

현재 cloth shader는 천 자체의 색과 rim light만 계산한다. stage shader는 floor에 도달한 spotlight를 계산하지만, 중간에 cloth가 있었는지 알 수 없다. light cone shader도 cone mesh의 world position과 fade만 사용하며, cloth와의 상호작용을 계산하지 않는다.

즉, 현재 구조에는 다음 정보가 없다.

- spotlight 관점에서 본 cloth depth
- 현재 floor/cone fragment가 cloth 뒤에 있는지 여부
- 천을 통과한 빛의 투과율

### 고려한 해결 후보

| 후보 | 장점 | 단점 | 이번 프로젝트 적용 여부 |
| --- | --- | --- | --- |
| 정식 shadow mapping | CG 알고리즘 설명 가치가 큼 | 불투명 그림자 중심이라 반투명 감쇠는 추가 설계 필요 | 일부 적용 |
| translucent shadow map 근사 | 반투명 물체 통과 감쇠를 설명하기 좋음 | 여러 겹의 천은 정확히 처리하기 어려움 | 적용 후보 |
| screen-space depth 비교 | 구현이 비교적 간단 | 카메라 시점 의존 artifact 가능 | 제외 |
| 단순 world-space 거리 기반 감쇠 | 빠름 | 천을 통과했다는 조건을 표현하기 어려움 | 제외 |

### 선택한 방향

spotlight 위치에서 cloth depth map을 한 번 렌더링하고, stage/light cone shader에서 light-space depth 비교를 수행한다. fragment가 cloth 뒤에 있다고 판단되면 빛을 완전히 제거하지 않고 `clothTransmittance` 값만큼 줄인다.

예상 기본값:

```text
clothTransmittance = 0.45
```

이 값은 반투명 천이 빛을 일부 통과시키지만, 통과 전보다 약해졌다는 차이를 분명히 보여주기 위한 값이다.

이 방법은 single-layer approximation이다. depth texture에는 spotlight에서 가장 가까운 cloth 표면 하나만 저장되므로, 천이 여러 겹으로 접혀 있어도 `clothTransmittance`가 겹 수만큼 누적되지는 않는다. 여러 겹 투과율 누적은 deep shadow map이나 다중 depth layer가 필요하므로 이번 범위에서는 제외한다.

## 문제 3. 바닥 빛 산란 부족

### 관찰

바닥에는 spotlight의 diffuse lighting과 emissive strip이 있지만, 빛이 바닥 표면에서 부드럽게 번지는 느낌은 약하다. 특히 stage floor가 어두운 재질이기 때문에 바닥에 닿은 조명 주변이 실제 무대처럼 퍼져 보이지 않는다.

### 예상 원인

현재 stage shader는 기본적으로 다음 항만 계산한다.

- ambient
- spotlight diffuse
- distance attenuation
- cone cutoff

이 모델은 직접 조명만 계산하므로, participating media나 bloom, surface scattering 같은 효과는 생기지 않는다. emissive strip도 geometry 자체만 밝게 보일 뿐 주변으로 번지는 항이 없다.

### 고려한 해결 후보

| 후보 | 장점 | 단점 | 이번 프로젝트 적용 여부 |
| --- | --- | --- | --- |
| post-process bloom | 시각 효과가 좋음 | FBO, bright pass, blur pass가 추가되어 범위가 커짐 | 제외 |
| volumetric fog/ray marching | 가장 물리적임 | 프로젝트 제한 조건에서 제외한 항목 | 제외 |
| floor radial glow shader | 구현량이 작고 효과가 명확함 | 물리 기반은 아님 | 적용 후보 |
| emissive strip glow quad | 구현이 쉽고 발표 비교가 좋음 | geometry 기반 fake 효과 | 적용 후보 |

### 선택한 방향

바닥 산란은 실제 volumetric scattering이 아니라 fake scattering으로 구현한다.

- stage shader에 spotlight hit point 주변 radial glow 항을 추가한다.
- emissive strip 주변에 낮은 alpha의 additive glow mesh를 추가한다.
- UI에서 floor scatter/glow on/off와 intensity를 조절하게 한다.

radial glow는 선형 감쇠보다 `exp(-k * r^2)` 또는 `smoothstep` 기반 falloff를 사용한다. 가능하면 spotlight outer cone이 floor에 투영되는 반경과 glow radius를 맞춰 hard circle처럼 보이지 않게 한다.

## 최종 판단

세 문제 모두 "현실적인 빛 전달"을 완전히 구현하지 않아서 생긴 문제라기보다는, 현재 프로젝트가 fake transparency와 fake volumetric cone을 단순 합성으로 처리하기 때문에 발생한 시각적 한계이다.

따라서 이번 수정의 목표는 상용 렌더러 수준의 정확성이 아니라 다음 세 가지이다.

1. 반투명 artifact를 줄여 장면이 더 안정적으로 보이게 한다.
2. 천을 통과한 빛이 감쇠된다는 알고리즘적 근거를 만든다.
3. 바닥 조명이 산란되는 것처럼 보이는 발표용 비교 모드를 만든다.
