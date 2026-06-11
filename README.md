# PBD 기반 반투명 천 시뮬레이션과 무대 조명 효과

C++ OpenGL로 구현한 컴퓨터그래픽스 기말 프로젝트입니다. CPU에서 PBD(Position Based Dynamics) 기반 cloth simulation을 직접 계산하고, OpenGL은 매 프레임 갱신된 mesh를 반투명 천과 무대 조명 효과로 렌더링합니다.

## 지원 기능

### PBD 천 시뮬레이션

- subdivided cloth grid mesh 생성
- particle 기반 cloth state 관리
- top edge pinned particles
- structural distance constraints
- shear distance constraints
- bending distance constraints
- gravity
- damping
- 시간 기반 gust를 포함한 wind force
- floor collision
- sphere collision
- solver iteration 조절
- 매 프레임 normal 재계산
- 매 프레임 VBO dynamic update

### OpenGL 렌더링

- GLFW/GLAD 기반 OpenGL 3.3 core profile 창 생성
- GLM 기반 camera/view/projection 계산
- VAO/VBO/EBO 기반 cloth mesh 렌더링
- vertex/fragment shader 분리
- alpha blending 기반 transparent cloth material
- opaque/transparent mode 비교
- opacity 조절
- depth write on/off 비교
- `gl_FrontFacing` 기반 double-sided cloth rendering
- Fresnel 계열 rim light shader
- rim light on/off, power, intensity 조절

### 무대 조명 효과

- 어두운 stage floor mesh
- spotlight 기반 floor lighting
- inner/outer cutoff 기반 soft spotlight
- emissive floor line/light strip
- transparent cone mesh 기반 fake volumetric light cone
- additive blending 기반 light cone rendering

### ImGui 비교 UI

실행 중 Dear ImGui 패널에서 다음 값을 조절할 수 있습니다.

- solver iterations
- damping
- wind strength
- floor collision on/off
- sphere collision on/off
- transparent cloth on/off
- opacity
- depth write on/off
- rim light on/off
- rim power/intensity
- spotlight on/off
- spotlight intensity
- emissive line intensity
- light cone on/off
- cone alpha/intensity

## 기본 파라미터

| 항목 | 값 |
| --- | ---: |
| solver iterations | `12` |
| damping | `0.990` |
| structural stiffness | `1.0` |
| shear stiffness | `0.88` |
| bending stiffness | `0.25` |
| wind direction | `(0.65, 0.12, 0.75)` normalized |
| wind strength | `2.4` |
| floor height | `-1.05` |
| sphere center | `(0.0, -0.35, -1.35)` |
| sphere radius | `0.55` |
| transparent cloth | `on` |
| opacity | `0.48` |
| depth write | `off` |
| rim light | `on` |
| rim power | `2.2` |
| rim intensity | `0.85` |
| spotlight | `on` |
| spotlight intensity | `4.2` |
| emissive line intensity | `1.35` |
| light cone | `on` |
| cone alpha | `0.16` |
| cone intensity | `1.15` |

## 빌드 방법

Visual Studio에서 다음 solution을 열고 `x64 Debug`로 실행합니다.

```powershell
C:\Sjy_Folder\ComputerGraphics\Final_project\CG_Final_Project\finalProject\finalProject.slnx
```

PowerShell에서 직접 빌드할 경우:

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" `
  "C:\Sjy_Folder\ComputerGraphics\Final_project\CG_Final_Project\finalProject\finalProject\finalProject.vcxproj" `
  /p:Configuration=Debug /p:Platform=x64 /m
```

## 조작 방법

- `W/A/S/D`: camera 이동
- 오른쪽 마우스 버튼 드래그: camera 회전
- scroll: zoom
- `ESC`: 종료

## 프로젝트 구조

```text
CG_Final_Project/finalProject/finalProject/src/
  main.cpp
  core/
    Camera.h / Camera.cpp
    Shader.h / Shader.cpp
  simulation/
    Particle.h
    Constraint.h
    Cloth.h / Cloth.cpp
  rendering/
    ClothRenderer.h / ClothRenderer.cpp
    StageRenderer.h / StageRenderer.cpp
  shaders/
    cloth.vert / cloth.frag
    stage.vert / stage.frag
    emissive.vert / emissive.frag
    light_cone.vert / light_cone.frag
```

## 문서

- [PBD 파라미터 튜닝 보고서](docs/step2_1_parameter_tuning_report.md)
- [Wind force 구현 보고서](docs/step2_2_wind_force_report.md)
- [Collision 구현 보고서](docs/step2_3_collision_report.md)
- [ImGui 제어 UI 보고서](docs/step2_4_imgui_controls_report.md)
- [투명 천과 림라이트 보고서](docs/step3_1_transparency_rim_report.md)
- [무대 조명 보고서](docs/step3_2_stage_lighting_report.md)
- [Fake volumetric light cone 보고서](docs/step3_3_fake_volumetric_cone_report.md)
- [최종 발표 비교 실험 체크리스트](docs/final_presentation_experiment_checklist.md)
- [추가 제안 사항](docs/future_improvement_suggestions.md)

## 검증 기록

- `x64 Debug` MSBuild 성공
- 경고 0개 / 오류 0개
- 실행 스모크 테스트 성공: OpenGL 창이 3초 이상 유지됨
- Claude `opus` 최종 코드 리뷰 승인: `Final approval: approved`
