# PBD 기반 반투명 천 시뮬레이션과 무대 조명 효과 구현

## 현재 단계

Step 2 구현 상태입니다.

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
- 매 프레임 normal 재계산과 VBO 업데이트

아직 shear/bending constraints, wind, collision, 반투명 렌더링, 무대 조명 효과는 구현하지 않았습니다.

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

1. shear constraint 추가: 각 quad의 두 대각선 거리 제약.
2. bending constraint 추가: 2칸 떨어진 particle 사이 거리 제약.
3. wind force 추가: normal 방향 또는 고정 방향 바람.
4. floor/sphere collision 추가.
5. solver iteration, damping, wind strength를 ImGui 파라미터로 노출.
6. alpha blending 기반 transparent cloth material 추가.
7. depth write on/off, rim light on/off 비교 모드 추가.
