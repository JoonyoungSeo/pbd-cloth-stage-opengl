# Step 3.5 실행 캡처 기반 퀄리티 개선 로그

## 목적

이 문서는 실제 OpenGL 실행 화면을 캡처하고, 그 캡처를 바탕으로 프로젝트 퀄리티 개선 목표를 정한 뒤, 시도 과정과 실패 과정, 해결 과정을 세세히 기록하기 위한 작업 로그이다.

이번 단계의 핵심 목표는 다음과 같다.

- 실제 실행 화면을 기준으로 문제를 확인한다.
- 캡처 자료를 저장해 이후 비교 자료로 사용한다.
- Claude `opus` 리뷰를 통해 개선 우선순위를 정한다.
- 각 구현 단계를 별도 commit/push 단위로 관리한다.

## Step 3.5.0 기준 빌드 확인

### 실행 명령

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" `
  "C:\Sjy_Folder\ComputerGraphics\Final_project\CG_Final_Project\finalProject\finalProject\finalProject.vcxproj" `
  /p:Configuration=Debug /p:Platform=x64 /m
```

### 결과

- 빌드 성공
- 경고 0개
- 오류 0개
- shader 파일 8개가 `x64/Debug/shaders`로 복사됨

## Step 3.5.0 기준 실행 캡처

### 캡처 파일

```text
docs/captures/step3_5_baseline_capture.png
```

### 캡처 방법

- Computer Use를 사용해 실행 중인 `finalProject.exe` 창을 찾았다.
- 대상 window title은 `PBD Cloth Stage - Step 3.3`이었다.
- Windows.Graphics.Capture 기반 캡처를 수행했다.
- 캡처 결과를 `docs/captures` 폴더에 저장했다.

### 기준 화면에서 직접 관찰한 문제

1. ImGui 패널이 장면 중앙 왼쪽에 떠 있어 cloth와 light cone 관찰을 방해한다.
2. ImGui 패널 폭이 좁아 `Spot Intensity`, `Line Emission`, `Cone Intensity` 등의 라벨이 잘린다.
3. fake volumetric light cone이 원뿔형 조명이라기보다 큰 반투명 삼각형 면처럼 보인다.
4. cloth와 light cone이 겹치는 부분에서 깊이 관계가 명확하지 않다.
5. floor lighting은 바닥에 닿은 빛이 퍼지는 느낌이 약하다.
6. 창 제목이 아직 `Step 3.3`으로 되어 있어 최종 README 방향과 맞지 않는다.

## Claude opus 리뷰 시도 기록

### 1차 시도

처음에는 캡처 경로와 관찰 내용을 Claude `opus`에 전달하고, `Read` 도구를 허용해 리뷰를 요청했다.

결과:

- 명령 자체는 exit code 0으로 종료되었다.
- 하지만 stdout이 비어 있었다.

판단:

- Claude CLI가 이미지 파일을 읽으려 했으나 응답을 만들지 못했거나, 출력이 없는 형태로 종료된 것으로 보인다.
- 이 결과는 정상 리뷰로 보기 어렵기 때문에 실패 과정으로 기록한다.

### 2차 시도

두 번째 시도에서는 도구 사용 없이 캡처 관찰 내용을 텍스트로 요약해서 Claude `opus`에 전달했다.

결과:

- 정상적으로 한국어 리뷰가 출력되었다.
- 다음 다섯 가지 개선 목표를 제안받았다.

## Claude opus가 제안한 개선 목표

1. ImGui 레이아웃 개선 및 클리핑 해결
   - 이유: UI가 cloth와 겹치고 라벨이 잘려 조작성이 떨어진다.
   - 구현 제안: ImGui 위치를 우측에 고정하고 폭을 늘리거나 auto resize를 사용한다.
   - 우선순위: 높음

2. volumetric light cone 3D 입체감 부여
   - 이유: 현재 cone이 평면 삼각형처럼 보여 무대 조명 느낌이 약하다.
   - 구현 제안: view direction 기반 falloff와 depth/floor fade를 추가한다.
   - 우선순위: 높음

3. cloth와 cone overlap의 투명 정렬 개선
   - 이유: 반투명 물체끼리 겹칠 때 blending 순서가 부자연스럽다.
   - 구현 제안: 우선 back-to-front triangle sorting을 적용하고, 필요하면 weighted blended OIT를 검토한다.
   - 우선순위: 중간

4. 바닥 glow/scattering 추가
   - 이유: 바닥에 닿은 spotlight가 밋밋하다.
   - 구현 제안: stage fragment shader에 지수 감쇠 기반 glow를 추가한다.
   - 우선순위: 중간

5. title/version 표기 정리
   - 이유: 창 제목이 `Step 3.3`으로 남아 있어 현재 프로젝트 상태와 맞지 않는다.
   - 구현 제안: title 문자열을 상수화하고 최종 프로젝트명으로 변경한다.
   - 우선순위: 낮음

## 이번 라운드의 구현 범위 결정

Claude 리뷰와 기준 캡처를 바탕으로 다음 순서로 작업한다.

### Step 3.5.1 캡처/리뷰 로그 문서화

- 이 문서를 추가한다.
- baseline capture 파일을 repository에 포함한다.
- commit/push한다.

### Step 3.5.2 발표용 조작성과 화면 정합성 개선

- 창 제목에서 `Step 3.3` 제거
- ImGui 패널 위치와 폭 개선
- 긴 라벨 클리핑 완화
- 발표용 preset button 추가
- 구현 후 캡처 저장
- commit/push

### Step 3.5.3 조명 시각 품질 개선

- light cone shader에 view/floor/radial falloff 추가
- floor shader에 fake scattering glow 추가
- 구현 후 캡처 저장
- Claude `opus`에 개선 후 관찰을 공유
- 필요한 보정 반영
- commit/push

### Step 3.5.4 투명 정렬 개선 검토 또는 구현

- 남은 시간이 충분하면 cloth triangle sorting을 구현한다.
- 구현량이 커서 위험하면 계획과 관찰 기록을 남기고 다음 단계로 분리한다.

## 예상 실패 가능성과 기록 원칙

다음 상황이 발생하면 이 문서에 즉시 기록한다.

- 앱 실행이 실패하는 경우
- Computer Use 캡처가 실패하는 경우
- Claude 리뷰가 timeout 또는 빈 출력으로 실패하는 경우
- shader 수정 후 compile/link 오류가 발생하는 경우
- 개선 후 화면이 더 나빠지는 경우
- UI는 좋아졌지만 발표용 비교성이 떨어지는 경우

## Step 3.5.2 구현 기록

### 변경한 항목

`main.cpp`에 다음 변경을 적용했다.

1. window title을 상수화했다.
   - 기존: `PBD Cloth Stage - Step 3.3`
   - 변경: `PBD Cloth Stage - Transparent Cloth and Lighting`

2. ImGui control panel을 우측 상단에 고정했다.
   - `ImGui::GetMainViewport()` 기준으로 위치를 계산했다.
   - panel width를 `380`으로 늘렸다.
   - `ImGuiWindowFlags_NoSavedSettings`를 사용해 이전 위치 저장값 때문에 패널이 다시 중앙으로 돌아오는 일을 피했다.

3. ImGui slider 폭을 조정했다.
   - `ImGui::PushItemWidth(205.0f)`를 사용했다.
   - baseline capture에서 잘리던 긴 라벨이 더 잘 보이도록 했다.

4. 발표용 preset button을 추가했다.
   - `Concert Look`
   - `Opaque Base`
   - `Low Iteration`
   - `Strong Wind`

### 빌드 결과

```text
빌드 성공
경고 0개
오류 0개
```

### 실행 실패 과정

처음에는 Computer Use API의 `sky.launch_app`에 exe 절대 경로를 전달해 실행을 시도했다.

```text
C:\Sjy_Folder\ComputerGraphics\Final_project\CG_Final_Project\finalProject\finalProject\x64\Debug\finalProject.exe
```

결과:

- launch 요청 후에도 `finalProject` window가 탐색되지 않았다.
- `finalProject window was not found after launch` 오류가 발생했다.

원인 추정:

- 현재 앱은 shader 파일을 상대 경로로 찾는다.
- Computer Use의 직접 exe launch는 원하는 working directory를 지정하지 못해 앱이 즉시 종료되었을 가능성이 있다.

해결:

- 작업 디렉터리를 `x64/Debug`로 지정해 앱을 실행했다.
- 이후 Computer Use로 window를 다시 탐색하고 캡처했다.

### 개선 후 캡처

```text
docs/captures/step3_5_2_ui_preset_capture.png
```

### 캡처 관찰

개선된 점:

- window title에서 `Step 3.3`이 제거되었다.
- control panel이 우측에 고정되어 cloth와 light cone 중앙 관찰을 덜 방해한다.
- preset button이 상단에 추가되어 발표 중 비교 실험을 빠르게 전환할 수 있다.
- baseline보다 라벨 잘림이 줄었다.

아직 남은 문제:

- light cone은 여전히 큰 반투명 평면처럼 보인다.
- cloth와 cone overlap은 여전히 자연스럽지 않다.
- floor glow/scattering은 아직 약하다.

따라서 다음 단계는 조명 시각 품질 개선으로 진행한다.
