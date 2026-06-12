# Step 3.4 예상외 결과 기록

## 목적

이 문서는 렌더링 오류 개선 과정에서 최초 분석이 틀렸거나, 예상하지 못한 결과가 나온 경우를 기록하기 위한 문서이다.

기록 대상은 다음과 같다.

- 빌드 실패
- shader compile/link 실패
- FBO 또는 depth texture 생성 실패
- depth/blending state 오류
- 반투명 정렬을 적용했는데 artifact가 줄지 않는 경우
- spotlight attenuation이 예상 방향과 다르게 적용되는 경우
- floor scattering/glow가 과도하게 밝거나 거의 보이지 않는 경우
- Claude `opus` 리뷰에서 원인 분석 또는 계획 오류가 지적된 경우

단순한 취향 차이, 색상 선호, 작은 수치 튜닝은 이 문서에 기록하지 않는다.

## 기록 형식

```md
## Finding N. 제목

- 최초 가설:
- 실제 관찰:
- 원인:
- 수정:
- 결과:
- 반영 여부:
```

## Finding 1. 초기 분석 단계에서 확인된 한계

- 최초 가설: 이미지의 겹침 문제는 주로 transparent cloth와 fake volumetric light cone의 draw order 및 depth write 설정 때문에 발생했을 가능성이 높다.
- 실제 관찰: 코드 확인 결과 light cone은 cloth보다 먼저 additive blending으로 렌더링되고, cloth는 이후 alpha blending으로 렌더링된다. 또한 cloth 내부 triangle sorting은 아직 없다.
- 원인: 단일 draw order와 일반 alpha blending만으로는 교차하거나 겹치는 반투명 geometry의 깊이 관계를 안정적으로 표현할 수 없다.
- 수정: 구현 계획에 cloth triangle sorting, transparent pass 분리, 필요 시 back/front two-pass cloth 렌더링을 추가했다.
- 결과: 아직 코드 구현 전이므로 실제 개선 정도는 런타임 비교 후 갱신한다.
- 반영 여부: 계획 문서에 반영함.

## Finding 2. 스포트라이트 감쇠 문제는 현재 shader 정보만으로 해결 불가

- 최초 가설: stage shader나 light cone shader의 attenuation 수치를 조절하면 천 통과 후 빛 감쇠를 어느 정도 표현할 수 있을 수 있다.
- 실제 관찰: 현재 shader에는 spotlight 관점에서 cloth가 fragment 앞에 있는지 판단할 정보가 없다.
- 원인: stage/light cone shader가 cloth depth 또는 light-space occlusion 정보를 받지 않는다. 따라서 단순 intensity 조절은 전체 조명을 줄일 뿐, "천을 통과한 부분만 감쇠"를 만들 수 없다.
- 수정: 구현 계획에 spotlight 관점 cloth depth map과 `clothTransmittance` 기반 감쇠를 추가했다.
- 결과: 아직 코드 구현 전이므로 실제 shadow acne, bias, 투과율 튜닝 결과는 구현 후 갱신한다.
- 반영 여부: 계획 문서에 반영함.

## Finding 3. 바닥 산란은 물리 기반 산란이 아니라 fake glow로 설명해야 함

- 최초 가설: stage shader의 spotlight 항을 보강하면 바닥 산란처럼 보이는 효과를 만들 수 있다.
- 실제 관찰: 현재 프로젝트 제한 조건에서 진짜 volumetric fog나 bloom pipeline은 제외되어 있다.
- 원인: 실제 산란 효과는 participating media, volumetric integration, post-process bloom 같은 추가 렌더링 단계가 필요하다.
- 수정: 구현 계획에서는 이를 "fake scattering" 또는 "floor glow"로 명시하고, radial glow와 additive glow mesh를 사용하는 방향으로 정리했다.
- 결과: 발표에서는 "물리 기반 산란"이 아니라 "무대 조명 느낌을 위한 근사 시각 효과"라고 설명한다.
- 반영 여부: 분석 문서와 계획 문서에 반영함.

## Claude opus 리뷰 기록

## Finding 4. Claude CLI 리뷰 실행 방식 조정

- 최초 가설: 문서 작성 후 Claude CLI에 repository read tool 권한을 주고 전체 문서 리뷰를 바로 받을 수 있을 것으로 예상했다.
- 실제 관찰: positional prompt와 `--allowedTools` 옵션 순서가 맞지 않으면 prompt가 tool 인자로 소비되어 입력이 없다는 오류가 발생했다. stdin 방식은 초기에는 한글 인코딩이 깨졌고, 전체 문서 또는 파일 읽기 방식의 opus 리뷰는 여러 차례 timeout이 발생했다.
- 원인: `--allowedTools`가 variadic option처럼 동작해 뒤쪽 prompt를 삼킬 수 있었고, PowerShell 기본 인코딩과 Claude stdin 인코딩이 맞지 않았다. 또한 전체 문서 리뷰는 opus 응답 시간이 현재 timeout보다 길었다.
- 수정: prompt를 먼저 두고 옵션을 뒤에 배치하는 방식으로 짧은 테스트를 통과했다. 최종 리뷰는 문서 전체 대신 핵심 설계 요약을 UTF-8 stdin으로 전달해 수행했다.
- 결과: Claude `opus` 리뷰가 성공했고, OpenGL 설계상 수정해야 할 항목을 받았다.
- 반영 여부: 리뷰 실행 과정과 결과를 이 문서에 기록함.

## Finding 5. Claude opus 1차 설계 리뷰 반영

- 최초 가설: 기존 계획의 depth bias `0.015`, triangle sorting, light cone/cloth 순서, floor glow 설명이 구현 계획으로 충분히 구체적일 것으로 예상했다.
- 실제 관찰: Claude 리뷰에서 depth bias가 너무 커 light leaking 또는 peter-panning을 만들 수 있고, translucent shadow map이 single-layer 근사임을 더 명확히 해야 하며, triangle sorting 비용과 정렬 기준도 구체화해야 한다고 지적했다.
- 원인: 초기 계획이 발표 수준의 큰 방향은 맞지만, 구현자가 바로 적용하기에는 bias 수치, sort key, triangle count budget, glow falloff가 덜 구체적이었다.
- 수정: `step3_4_rendering_fix_plan.md`에 다음 내용을 반영했다.
  - triangle sorting 기준을 `dot(triangleCentroid - cameraPosition, cameraForward)`로 명시
  - 기본 cloth 삼각형 수 `1280`개와 권장 상한 `10,000` triangles 이하 명시
  - attenuation map을 single-layer approximation으로 명시
  - depth bias 기본값을 `0.015`에서 `0.003`으로 낮춤
  - `glPolygonOffset(1.0, 1.0)` 사용 계획 추가
  - light cone은 sorted cloth 이후 additive pass로 그리는 목표 순서 명확화
  - floor glow falloff를 `exp(-k * r^2)`로 구체화
  - back face pass normal flip 필요성 명시
- 결과: 계획 문서가 더 구현 가능한 형태로 보정되었다.
- 반영 여부: 분석 문서와 계획 문서에 반영함.
