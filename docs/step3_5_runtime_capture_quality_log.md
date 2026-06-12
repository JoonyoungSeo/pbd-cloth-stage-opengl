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

## Step 3.5.3 조명 시각 품질 개선 기록

### 목표

Step 3.5.2 캡처에서 아직 남아 있던 다음 문제를 줄이는 것이 목표였다.

- fake volumetric light cone이 여전히 큰 반투명 면처럼 보인다.
- 바닥에 닿은 빛이 충분히 퍼져 보이지 않는다.
- cloth와 cone이 겹칠 때 cone이 지나치게 화면을 덮는 느낌이 있다.

### 1차 구현

`stage.frag`에 floor scatter 항을 추가했다.

핵심 식:

```glsl
float floorDistance = length(vWorldPos.xz - uSpotTarget.xz);
float scatterFalloff = exp(-uFloorScatterFalloff * floorDistance * floorDistance);
```

이 값에 spotlight cone factor, distance attenuation, user intensity를 곱해 stage floor 색에 더했다.

`light_cone.frag`에는 다음 항을 추가했다.

- cone height 기준 fade
- floor 근처 fade
- camera view direction 기반 fade
- radial edge softness
- 약한 dust noise

또한 render order를 변경했다.

기존:

```text
stage floor -> emissive strips -> light cone -> transparent cloth -> ImGui
```

변경:

```text
stage floor -> emissive strips -> transparent cloth -> light cone -> ImGui
```

이유:

- light cone은 additive pass이므로 최종적으로 더해지는 조명 느낌을 주는 편이 더 자연스럽다.
- cloth가 뒤에 덮으면서 cone을 어둡게 만드는 고정 순서 artifact를 줄인다.

### 1차 구현 결과

캡처 파일:

```text
docs/captures/step3_5_3_lighting_capture.png
```

관찰:

- 바닥에 blue glow가 생겼다.
- cone의 과도한 밝기가 줄었다.
- UI는 계속 우측에 안정적으로 배치되었다.
- 그러나 cone 표면 느낌은 아직 남아 있었다.

### Claude opus 피드백

1차 구현 후 Claude `opus`에 다음 내용을 공유했다.

- baseline 문제
- 변경한 구현 내용
- 개선 후 관찰
- capture path

Claude는 다음 판단을 내렸다.

- UI와 floor glow는 개선되었다.
- cone은 여전히 surface처럼 보인다.
- 한 번 더 tuning 후 commit하는 것이 좋다.

Claude가 제안한 수정:

```glsl
float radialT = radialDistance / expectedRadius;
float edgeSoftness = exp(-2.5 * radialT * radialT);
```

그리고 alpha 계산에서 기존의 최소 기여도 floor를 제거하라고 제안했다.

### Claude 제안값 시험 결과

변경한 기본값:

```text
Cone Alpha = 0.08
Cone Intensity = 1.20
```

실패 캡처:

```text
docs/captures/step3_5_3_claude_tuning_too_faint.png
```

실제 관찰:

- cone이 거의 사라졌다.
- floor glow와 cloth는 보이지만, volumetric light cone on/off 비교가 발표에서 약해졌다.

원인:

- Claude의 radial gradient 제안은 cone 내부를 채우는 volume fragment가 있다는 전제에서는 타당하다.
- 하지만 현재 구현은 실제 volume mesh가 아니라 cone의 side shell triangle만 렌더링한다.
- shell 표면의 fragment는 대부분 `radialDistance ~= expectedRadius`에 가까우므로 `exp(-2.5 * radialT^2)`가 거의 `exp(-2.5)` 수준까지 떨어진다.
- 그 결과 alpha가 너무 낮아졌다.

판단:

- Claude의 방향성은 맞았지만, 현재 geometry 표현 방식에는 그대로 적용하기 어렵다.
- 이 결과는 예상과 다른 결과였으므로 실패 과정으로 기록한다.

### 최종 보정

shell cone mesh가 완전히 사라지지 않도록 edge softness에 최소 기여도를 남겼다.

최종 식:

```glsl
float edgeSoftness = 0.25 + 0.75 * exp(-1.1 * radialT * radialT);
```

최종 기본값:

```text
Cone Alpha = 0.11
Cone Intensity = 1.15
Floor Scatter Amount = 0.32
Floor Scatter Falloff = 1.15
```

최종 캡처:

```text
docs/captures/step3_5_3_lighting_final_capture.png
```

최종 관찰:

- cone은 baseline보다 덜 밝고 덜 지배적이다.
- Claude 제안값만 적용했을 때처럼 사라지지는 않는다.
- floor scatter가 바닥에 닿은 빛의 존재감을 보강한다.
- 이 구현은 진짜 volumetric fog가 아니라 shell mesh 기반 fake volumetric cone임을 발표에서 명확히 설명해야 한다.

### 빌드 결과

최종 보정 후 빌드 결과:

```text
빌드 성공
경고 0개
오류 0개
```

### 남은 한계

- cone은 여전히 완전한 volume이 아니라 surface shell이다.
- 더 자연스러운 volumetric look은 camera-facing slice mesh, billboard stack, ray marching, 또는 weighted blended OIT가 필요하다.
- 이번 단계에서는 프로젝트 제한 조건에 맞춰 shader falloff와 alpha tuning으로 개선하는 선에서 마무리한다.

## Step 3.5.4 Cloth Triangle Sorting 구현 기록

### 목표

원래 이미지에서 가장 거슬렸던 문제 중 하나는 반투명 cloth와 light cone이 겹칠 때 깊이 관계가 불안정해 보인다는 점이었다.

이번 단계에서는 완전한 OIT 대신, 프로젝트 범위에 맞춰 camera 기준 triangle back-to-front sorting을 구현했다.

### 구현한 내용

1. `Camera`에 `front()` getter를 추가했다.
   - triangle depth를 camera forward 방향 기준으로 계산하기 위해 필요했다.

2. `ClothRenderer`에 index buffer 갱신 경로를 추가했다.
   - 기존 vertex buffer는 PBD 결과에 따라 계속 갱신한다.
   - index buffer는 transparent mode에서 camera 기준 정렬된 순서로 갱신한다.

3. 정렬 기준은 다음과 같다.

```cpp
triangleDepth = dot(triangleCentroid - cameraPosition, cameraForward)
```

4. depth가 큰 triangle을 먼저 그린다.
   - camera forward 방향으로 더 멀리 있는 triangle이 먼저 그려지도록 했다.

5. ImGui에 `Triangle Sorting` checkbox를 추가했다.
   - 발표 중 sorting on/off 비교가 가능하다.
   - 기본값은 on이다.
   - `Opaque Base` preset에서는 off로 전환된다.

### 구현 이유

일반 alpha blending은 draw order에 의존한다.

```text
result = src * alpha + dst * (1 - alpha)
```

따라서 cloth triangle이 camera 기준으로 뒤쪽부터 앞쪽으로 그려지면 self-overlap artifact를 일부 줄일 수 있다.

### 빌드 결과

```text
빌드 성공
경고 0개
오류 0개
```

### 실행 캡처

```text
docs/captures/step3_5_4_triangle_sorting_capture.png
```

### 관찰 결과

확인된 개선:

- UI에서 `Triangle Sorting` 항목이 정상적으로 표시된다.
- 정렬이 켜진 상태에서도 FPS는 약 60 근처로 유지된다.
- 기본 cloth 해상도는 `1280` triangles이므로 CPU sorting과 EBO update 비용이 현재 규모에서는 크지 않다.

남은 한계:

- triangle sorting은 완전한 order-independent transparency가 아니다.
- cloth triangle이 실제로 서로 교차하면 단일 정렬 순서로 완벽히 해결할 수 없다.
- light cone과 cloth 사이의 정확한 투과/감쇠는 여전히 shadow map 또는 translucent attenuation pass가 필요하다.

판단:

- 이번 단계의 sorting은 "발표용 비교 기능"과 "가벼운 artifact 완화" 목적에 적합하다.
- 완전한 OIT나 deep transparency는 프로젝트 제한 조건에 맞춰 제외하는 것이 맞다.

## Step 3.5 최종 Claude opus 리뷰와 반영

### 리뷰 요청 내용

Step 3.5에서 수행한 다음 항목을 Claude `opus`에 공유했다.

- UI 우측 패널, preset, title 정리
- floor scatter 추가
- light cone shader falloff 및 additive pass 순서 변경
- Claude gaussian radial tuning 실패와 그 원인 기록
- cloth triangle sorting 구현
- 빌드 성공 및 실행 캡처 파일 목록

### Claude 판정

Claude는 다음과 같이 판정했다.

```text
커밋/푸시 가능.
빌드가 통과했고 런타임 캡처로 기능 검증이 되었으며,
known limits도 문서화되어 있다.
```

### 지적된 항목

중간 등급:

1. `ClothRenderer` move constructor / move assignment에서 `sortedIndices_`를 이동하지 않음
2. sorting 시 `sortedIndices_` capacity가 충분한 경우에도 매 프레임 reserve 호출
3. sorting off 상태에서 `restoreTriangleOrder`가 매 프레임 원본 index를 다시 업로드

낮은 등급:

1. `Low Iteration`, `Strong Wind` preset이 일부 값을 명시하지 않아 이전 preset 상태가 남을 수 있음
2. model matrix가 항등인데 normal matrix inverse를 매 프레임 계산함

### 반영한 수정

반영한 항목:

- `sortedIndices_`를 move constructor와 move assignment에서 `std::move`하도록 수정
- `usingSortedIndices_` 플래그를 추가해 원본 index 복원이 필요한 경우에만 EBO를 다시 업로드하도록 수정
- `sortedIndices_` capacity가 부족한 경우에만 `reserve`하도록 수정
- `Low Iteration`, `Strong Wind` preset에서 opacity, depth write, rim, spotlight, scatter, cone 값을 명시하도록 수정

반영하지 않은 항목:

- normal matrix inverse 최적화는 이번 단계에서 제외했다.
- 현재 model matrix가 항등이라 비용이 작고, 향후 stage 또는 cloth model transform을 추가할 경우 현재 구조가 더 일반적이기 때문이다.

### 최종 판단

리뷰에서 나온 correctness 문제는 없었다. 효율성과 preset 일관성 문제는 반영했으므로 Step 3.5 구현은 커밋 가능한 상태로 본다.

### 최종 빌드 중 발생한 실패와 해결

리뷰 반영 후 첫 빌드에서 다음 오류가 발생했다.

```text
LINK : fatal error LNK1168:
finalProject.exe을(를) 쓰기용으로 열 수 없습니다.
```

원인:

- 이전 실행 캡처를 위해 열어 둔 `finalProject.exe` 프로세스가 아직 살아 있어 linker가 exe를 덮어쓸 수 없었다.

해결:

- Computer Use로 실행 창에 `Escape`를 보내 앱을 종료했다.
- 같은 MSBuild 명령을 다시 실행했다.

최종 결과:

```text
빌드 성공
경고 0개
오류 0개
```
