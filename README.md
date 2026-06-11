# PBD 기반 반투명 천 시뮬레이션과 무대 조명 효과 구현

## 현재 단계

최종 구현 정리 단계입니다.

- Visual Studio C++ OpenGL 프로젝트 확장
- GLFW/GLAD 초기화
- WASD, 우클릭 마우스 드래그, scroll 기반 camera
- subdivided cloth grid mesh 생성
- VAO/VBO/EBO 기반 cloth 렌더링
- vertex/fragment shader 분리
- CPU 기반 PBD 기본 루프 연결
- top edge pinned particles
- gravity, damping
- structural distance constraints
- shear distance constraints
- bending distance constraints
- 파라미터 스윕 기반 기본값 선정
- 시간 기반 gust를 사용하는 wind force
- floor collision
- sphere collision
- 매 프레임 normal 재계산과 VBO 업데이트
- Dear ImGui 기반 실시간 파라미터 UI
- alpha blending 기반 transparent cloth material
- opaque/transparent mode 비교
- depth write on/off 비교
- rim light shader 및 on/off 비교
- stage floor mesh
- spotlight 기반 floor lighting
- emissive floor line/light strip
- transparent cone mesh 기반 fake volumetric light cone
- additive blending 기반 light cone 렌더링

발표 비교 실험과 추가 제안 사항은 별도 문서로 정리했습니다.

## 현재 기본값

- solver iterations: `12`
- damping: `0.990`
- structural stiffness: `1.0`
- shear stiffness: `0.88`
- bending stiffness: `0.25`
- wind direction: `(0.65, 0.12, 0.75)` normalized
- wind strength: `2.4`
- floor height: `-1.05`
- sphere center: `(0.0, -0.35, -1.35)`
- sphere radius: `0.55`
- transparent cloth: `on`
- opacity: `0.48`
- depth write: `off`
- rim light: `on`
- rim power: `2.2`
- rim intensity: `0.85`
- spotlight: `on`
- spotlight intensity: `4.2`
- emissive line intensity: `1.35`
- light cone: `on`
- cone alpha: `0.16`
- cone intensity: `1.15`

파라미터 선정 근거는 다음 문서에 정리했습니다.

- `docs/step2_1_parameter_tuning_report.md`
- `docs/step2_2_wind_force_report.md`
- `docs/step2_3_collision_report.md`
- `docs/step2_4_imgui_controls_report.md`
- `docs/step3_1_transparency_rim_report.md`
- `docs/step3_2_stage_lighting_report.md`
- `docs/step3_3_fake_volumetric_cone_report.md`
- `docs/final_presentation_experiment_checklist.md`
- `docs/future_improvement_suggestions.md`

## 빌드

Visual Studio에서 다음 파일을 열고 `x64 Debug`로 실행합니다.

```powershell
C:\Sjy_Folder\ComputerGraphics\Final_project\CG_Final_Project\finalProject\finalProject.slnx
```

PowerShell에서 빌드할 경우:

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" `
  "C:\Sjy_Folder\ComputerGraphics\Final_project\CG_Final_Project\finalProject\finalProject\finalProject.vcxproj" `
  /p:Configuration=Debug /p:Platform=x64 /m
```

## 조작

- `W/A/S/D`: camera 이동
- 오른쪽 마우스 버튼 드래그: camera 회전
- scroll: zoom
- `ESC`: 종료

ImGui 패널에서 다음 값을 실시간으로 조절할 수 있습니다.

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

## 남은 선택 작업

1. shadow mapping
2. triangle back-to-front sorting
3. weighted blended OIT
4. fixed timestep + sub-stepping
5. preset button UI
6. 비교 스크린샷 캡처
