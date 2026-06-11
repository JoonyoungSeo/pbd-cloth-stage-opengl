# Step 2.4 ImGui 파라미터 UI 구현 보고서

## 목표

이번 단계의 목표는 PBD cloth가 이미 갖고 있는 핵심 변수를 실행 중에 조절할 수 있게 만드는 것이다. 이후 발표에서 solver iteration, wind strength, collision on/off 같은 비교 실험을 빠르게 보여줘야 하므로, 콘솔 재빌드 없이 한 화면에서 값을 바꿀 수 있는 UI를 우선 구현했다.

## 추가 의존성

- Dear ImGui `v1.92.8`
- 사용 파일:
  - `imgui.cpp`
  - `imgui_draw.cpp`
  - `imgui_tables.cpp`
  - `imgui_widgets.cpp`
  - `backends/imgui_impl_glfw.cpp`
  - `backends/imgui_impl_opengl3.cpp`

ImGui는 별도 라이브러리로 빌드하지 않고 Visual Studio 프로젝트에 직접 컴파일 소스로 추가했다. 이렇게 하면 기존 GLFW/GLAD/OpenGL 초기화 흐름과 같이 관리할 수 있고, 프로젝트를 다른 PC에서 열 때 추가 빌드 단계가 줄어든다.

## UI에 노출한 변수

| 항목 | UI 범위 | 기본값 | 이유 |
| --- | ---: | ---: | --- |
| Solver Iterations | `1` - `32` | `12` | `1 / 5 / 10 / 12+` 비교를 모두 포함하면서, 과도하게 높은 반복 횟수로 FPS가 무너지는 범위는 피했다. |
| Damping | `0.950` - `0.999` | `0.990` | 천이 지나치게 빠르게 죽는 값과 장시간 떨리는 값을 모두 비교할 수 있는 좁은 실험 범위다. |
| Wind Strength | `0.0` - `8.0` | `2.4` | 바람 없음, 중간 바람, 강한 바람을 발표 중 즉시 비교할 수 있다. |
| Floor Collision | on/off | on | collision object 유무 비교를 위해 필요하다. |
| Sphere Collision | on/off | on | 천이 장애물과 상호작용하는 장면과 단순 낙하 장면을 비교하기 위해 필요하다. |

## 입력 방식 변경

기존에는 마우스 커서가 항상 카메라에 캡처되어 있었다. ImGui 조작을 위해 기본 상태에서는 커서를 보이게 하고, 오른쪽 마우스 버튼을 누르고 있을 때만 카메라 회전이 동작하도록 변경했다.

- `W/A/S/D`: 카메라 이동
- 오른쪽 마우스 버튼 드래그: 카메라 회전
- 스크롤: 카메라 줌
- `ESC`: 종료

ImGui가 키보드나 마우스를 사용 중일 때는 카메라 입력이 충돌하지 않도록 처리했다.

## 발표 활용

이번 단계부터 다음 비교 실험은 UI 조작만으로 보여줄 수 있다.

1. solver iteration `1 / 5 / 10 / 12+`
2. wind strength `0 / 2.4 / 5.0+`
3. floor collision on/off
4. sphere collision on/off

투명 렌더링, depth write, rim light, fake volumetric light cone은 아직 구현하지 않았으므로 다음 단계에서 별도 UI 항목으로 추가한다.

## 다음 TODO

- alpha blending 기반 transparent cloth material 추가
- opaque/transparent mode UI 추가
- depth write on/off 비교 UI 추가
- rim light shader 및 on/off UI 추가
