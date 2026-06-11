# PBD 기반 반투명 천 시뮬레이션과 무대 조명 효과 구현

## 현재 단계

Step 1 구현 상태입니다.

- Visual Studio C++ OpenGL 프로젝트 확장
- GLFW/GLAD 초기화
- WASD, mouse, scroll 기반 camera
- 정적 subdivided cloth grid mesh 생성
- VAO/VBO/EBO 기반 cloth 렌더링
- vertex/fragment shader 분리

아직 PBD 시뮬레이션, 반투명 렌더링, 무대 조명 효과는 구현하지 않았습니다.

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

1. `Particle` 구조체 추가: position, previousPosition, velocity, inverseMass, pinned 상태.
2. `DistanceConstraint` 추가: particle pair와 restLength 저장.
3. top edge particles pinning 적용.
4. gravity와 velocity 기반 predicted position 계산.
5. structural constraints만 먼저 solver에 연결.
6. 매 프레임 particle position을 cloth vertex buffer에 반영.
7. structural 단계 확인 후 shear, bending, damping, wind, collision 순서로 확장.
