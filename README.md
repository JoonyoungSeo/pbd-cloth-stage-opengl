# PBD 기반 반투명 천 시뮬레이션과 무대 조명 효과 구현

## 현재 단계

Step 2.3 구현 상태입니다.

- Visual Studio C++ OpenGL 프로젝트 확장
- GLFW/GLAD 초기화
- WASD, mouse, scroll 기반 camera
- 정적 subdivided cloth grid mesh 생성
- VAO/VBO/EBO 기반 cloth 렌더링
- vertex/fragment shader 분리
- CPU 기반 PBD 기본 루프 연결
- top edge pinned particles
- gravity, damping
- structural distance constraints
- shear distance constraints
- bending distance constraints
- 파라미터 스윕 기반 기본값 튜닝
- normal 노출도와 시간 기반 gust를 사용하는 wind force
- floor collision
- sphere collision
- 매 프레임 normal 재계산과 VBO 업데이트

아직 반투명 렌더링, 무대 조명 효과는 구현하지 않았습니다.

현재 튜닝 기본값:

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

튜닝 근거는 `docs/step2_1_parameter_tuning_report.md`에 정리했습니다.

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
- mouse: 시점 회전
- scroll: zoom
- `ESC`: 종료

## 다음 TODO

1. solver iteration, damping, wind strength를 ImGui 파라미터로 노출.
2. alpha blending 기반 transparent cloth material 추가.
3. depth write on/off, rim light on/off 비교 모드 추가.
