# 추가 제안 사항

## 1. Shadow Mapping

현재 장면에는 spotlight와 stage floor가 있지만 cloth가 floor에 그림자를 드리우지는 않는다. 시간이 허용된다면 spotlight 기준 shadow map을 추가하면 천과 무대가 같은 공간에 있다는 느낌이 강해진다.

추천 범위:

- depth-only framebuffer 생성
- spotlight view/projection matrix 계산
- cloth를 depth map에 먼저 렌더링
- stage shader에서 shadow factor 적용

주의점:

- bias, peter-panning, acne 문제가 생길 수 있다.
- 발표 시간이 짧다면 현재 fake volumetric cone과 rim light가 더 안정적인 시각 효과다.

## 2. Triangle Back-to-Front Sorting

현재 투명 cloth는 일반 alpha blending과 depth write off/on 비교를 사용한다. 완전한 OIT는 범위에서 제외했지만, 카메라 기준 triangle depth를 정렬해서 EBO를 매 프레임 갱신하면 self-overlap artifact를 일부 줄일 수 있다.

추천 범위:

- cloth triangle 단위 center depth 계산
- camera view space z 기준 정렬
- dynamic EBO 업데이트
- ImGui에 sorting on/off 추가

주의점:

- cloth가 매 프레임 변형되므로 정렬 비용이 추가된다.
- triangle 단위 정렬은 교차 geometry 문제를 완전히 해결하지 못한다.

## 3. Weighted Blended OIT

더 높은 품질을 목표로 한다면 weighted blended OIT를 적용할 수 있다. depth peeling보다 구현 부담이 낮으면서도 일반 alpha blending보다 자기 겹침 artifact를 줄일 수 있다.

추천 범위:

- accumulation color buffer
- revealage buffer
- final composite pass
- transparent cloth 전용 OIT path

주의점:

- framebuffer와 후처리 pass가 추가된다.
- 현재 기말 프로젝트 범위에서는 depth write 비교와 artifact 설명만으로도 충분하다.

## 4. Fixed Timestep + Sub-Stepping

현재는 `dt`를 `1/30s`로 clamp하여 큰 프레임 지연에서 폭발을 줄인다. 더 안정적인 물리 시뮬레이션을 원한다면 fixed timestep accumulator와 sub-stepping을 적용할 수 있다.

추천 범위:

- fixed simulation step `1/120s`
- frame delta accumulator
- 한 프레임 최대 sub-step 수 제한
- interpolation은 필요 시 렌더링 단계에서만 적용

기대 효과:

- FPS 변화에 따른 cloth motion 차이 감소
- sphere collision tunneling 가능성 감소
- solver iteration 비교 실험의 재현성 증가

## 5. Parameter Preset Buttons

현재는 ImGui slider/check box로 모든 비교를 수행할 수 있다. 발표 흐름을 더 매끄럽게 하려면 preset button을 추가할 수 있다.

추천 preset:

- `Stable Cloth`: solver `12`, damping `0.990`, wind `2.4`
- `Low Iteration`: solver `1`, wind `2.4`
- `Strong Wind`: solver `12`, wind `5.5`
- `Opaque Baseline`: transparent off, rim off, cone off
- `Concert Look`: transparent on, rim on, spotlight on, cone on

## 6. Visual Capture

최종 제출 자료에는 같은 카메라 위치에서 비교 스크린샷을 넣는 것이 좋다.

추천 캡처:

- solver iteration `1 / 5 / 12`
- wind `0 / 2.4 / 5.0`
- opaque vs transparent
- depth write off vs on
- rim light off vs on
- light cone off vs on

## 7. 코드 정리

프로젝트 규모가 더 커진다면 다음 구조 정리를 고려할 수 있다.

- `RenderSettings` 구조체로 UI/render 파라미터 묶기
- `StageLight` 클래스로 spotlight uniform 관리 분리
- `ComparisonPreset` enum 추가
- CMake 기반 빌드 파일 추가

현재 Visual Studio 프로젝트 제출에는 필수는 아니지만, 확장성과 발표 준비에는 도움이 된다.
