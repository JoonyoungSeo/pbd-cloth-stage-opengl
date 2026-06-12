# Step 3.4 렌더링 오류 개선 구현 계획

## 목표

현재 구현된 PBD cloth stage 장면에 다음 개선을 추가한다.

1. 반투명 천과 fake volumetric light cone의 겹침 artifact 완화
2. 반투명 천을 통과한 spotlight의 감쇠 표현
3. 바닥 조명의 fake scattering/glow 표현

완전한 OIT, 정식 volumetric fog, full bloom pipeline은 프로젝트 제한 조건에 맞춰 제외한다. 대신 OpenGL 수업 프로젝트 규모에서 설명 가능한 근사 알고리즘을 구현한다.

## 구현 순서

### 1. 렌더 pass 정리

`main.cpp`의 렌더 순서를 다음 구조로 정리한다.

```text
1. cloth light-space depth pass
2. opaque stage floor pass
3. emissive strip pass
4. transparent pass
   4-1. sorted transparent cloth
   4-2. light cone
   4-3. strip glow
5. ImGui pass
```

상태 변경은 pass 단위로 명확히 관리한다.

- opaque pass: depth test on, depth write on, blending off
- transparent pass: depth test on, depth write off, blending on
- additive glow/cone pass: `glBlendFunc(GL_SRC_ALPHA, GL_ONE)`
- alpha cloth pass: `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`

이 순서는 현재 구현의 "light cone 먼저, cloth 나중" 순서에서 생기는 합성 오류를 줄이기 위한 목표 구조이다. fake light cone은 additive 효과이므로, sorted cloth가 framebuffer에 먼저 합성된 뒤 마지막 계열의 transparent/additive pass에서 더한다.

### 2. cloth triangle sorting 추가

`ClothRenderer`에 camera 기준 triangle sorting 기능을 추가한다.

변경 방향:

- 기존 index buffer는 유지한다.
- 매 프레임 transparent mode일 때 cloth triangle 중심을 view space 또는 camera distance 기준으로 정렬한다.
- 정렬된 index 배열을 EBO에 `glBufferSubData`로 업데이트한다.
- UI에 `Triangle Sorting` on/off를 추가해 발표 비교가 가능하게 한다.

정렬 기준:

```text
triangleDepth = dot(triangleCentroid - cameraPosition, cameraForward)
farther triangle first
```

주의점:

- 삼각형이 서로 교차하는 경우는 sorting만으로 완전히 해결되지 않는다.
- cloth가 심하게 접히는 순간에는 artifact가 일부 남을 수 있다.
- CPU sorting과 EBO 재업로드는 삼각형 수가 커질수록 비용이 증가한다.
- 기본 cloth 해상도 `32 x 20`에서는 삼각형 수가 `1280`개라 실시간 비교 모드로 적절하다.
- 발표용 권장 상한은 약 `10,000` triangles 이하로 둔다.
- 이 한계는 `unexpected_findings` 문서와 발표 설명에 반영한다.

### 3. double-sided transparent cloth 개선

현재 shader는 `gl_FrontFacing`으로 양면 normal을 처리한다. 렌더링 안정성을 높이기 위해 필요하면 다음 pass를 적용한다.

```text
1. back face만 먼저 draw
2. front face를 나중 draw
```

이 방식은 완전한 투명 정렬은 아니지만 얇은 천이 카메라를 향해 접힐 때 front/back 혼합이 덜 튀게 만든다.

back face pass에서도 shader는 `gl_FrontFacing`을 사용해 normal을 뒤집어야 한다. 현재 cloth shader와 같은 방식으로 `if (!gl_FrontFacing) normal = -normal` 계열 처리를 유지한다.

UI 항목:

- `Two Pass Cloth` on/off

### 4. spotlight cloth attenuation map 추가

spotlight 위치에서 cloth만 depth texture에 렌더링하는 pass를 추가한다.

추가 리소스:

- depth framebuffer
- depth texture
- light view matrix
- light projection matrix
- cloth depth vertex/fragment shader

shader 사용:

- `stage.frag`: floor fragment가 cloth 뒤에 있으면 spotlight 항을 `clothTransmittance`만큼 줄인다.
- `light_cone.frag`: cone fragment가 cloth 뒤에 있으면 cone alpha 또는 intensity를 줄인다.

기본 파라미터:

| 항목 | 기본값 | 이유 |
| --- | ---: | --- |
| attenuation map | on | 문제 해결 효과를 기본 화면에서 확인하기 위함 |
| cloth transmittance | `0.45` | 반투명 천이 빛을 일부 통과시키되 차이가 보이도록 설정 |
| depth bias | `0.003` | light leaking을 줄이면서 self-shadow acne를 완화하기 위한 시작값 |
| map resolution | `1024` | 구현 복잡도와 품질의 균형 |

shadow acne 보정은 가능하면 depth pass에서 `glPolygonOffset(1.0, 1.0)`을 함께 사용한다. fragment shader의 상수 bias만 크게 주면 cloth edge 주변에 peter-panning 또는 light leaking이 생길 수 있다.

이 attenuation map은 single-layer approximation이다. depth texture는 spotlight에서 가장 가까운 cloth 표면만 저장하므로, 여러 겹으로 접힌 천의 투과율이 자동으로 누적되지는 않는다.

UI 항목:

- `Cloth Light Attenuation` on/off
- `Cloth Transmittance`
- `Light Depth Bias`

### 5. floor scattering/glow 추가

`stage.frag`에 spotlight hit point 주변의 radial glow 항을 추가한다.

예상 식:

```glsl
float distToSpotCenter = length(vWorldPos.xz - uSpotTarget.xz);
float floorScatter = exp(-uFloorScatterFalloff * distToSpotCenter * distToSpotCenter)
                   * uFloorScatterIntensity;
```

이 항은 spotlight cone 내부에서 더 강하게 적용하고, cloth attenuation map 결과도 반영한다. glow radius는 가능하면 spotlight outer cone이 floor에 투영되는 범위와 맞춰 hard circle처럼 보이지 않게 한다.

emissive strip 주변은 별도 glow mesh 또는 shader 항으로 처리한다.

기본 파라미터:

| 항목 | 기본값 | 이유 |
| --- | ---: | --- |
| floor scatter | on | 산란 문제 해결 효과를 기본 화면에서 확인하기 위함 |
| scatter intensity | `0.35` | stage floor를 과하게 밝히지 않는 수준 |
| scatter falloff | `1.4` | spotlight 중심에서 자연스럽게 사라지는 범위 |
| strip glow intensity | `0.45` | emissive strip 주변 번짐을 보조 |

UI 항목:

- `Floor Scatter` on/off
- `Scatter Intensity`
- `Scatter Falloff`
- `Strip Glow` on/off
- `Strip Glow Intensity`

## 수정 대상 파일

주요 수정 파일:

- `CG_Final_Project/finalProject/finalProject/src/main.cpp`
- `CG_Final_Project/finalProject/finalProject/src/rendering/ClothRenderer.h`
- `CG_Final_Project/finalProject/finalProject/src/rendering/ClothRenderer.cpp`
- `CG_Final_Project/finalProject/finalProject/src/rendering/StageRenderer.h`
- `CG_Final_Project/finalProject/finalProject/src/rendering/StageRenderer.cpp`
- `CG_Final_Project/finalProject/finalProject/src/shaders/stage.frag`
- `CG_Final_Project/finalProject/finalProject/src/shaders/light_cone.frag`

추가 shader 후보:

- `cloth_depth.vert`
- `cloth_depth.frag`

## 테스트 기준

### 빌드

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" `
  "C:\Sjy_Folder\ComputerGraphics\Final_project\CG_Final_Project\finalProject\finalProject\finalProject.vcxproj" `
  /p:Configuration=Debug /p:Platform=x64 /m
```

빌드 기준:

- `Debug|x64` 빌드 성공
- shader 파일 누락 없음
- FBO 생성 실패 없음
- uniform location 누락으로 인한 런타임 오류 없음

### 런타임 관찰

확인할 장면:

1. camera를 움직여 cloth와 light cone이 겹치는 구도를 만든다.
2. `Triangle Sorting` on/off를 비교한다.
3. `Cloth Light Attenuation` on/off를 비교한다.
4. `Cloth Transmittance`를 `0.2 / 0.45 / 0.8`로 비교한다.
5. `Floor Scatter` on/off를 비교한다.
6. `Strip Glow` on/off를 비교한다.

성공 기준:

- 겹치는 삼각형 경계 artifact가 이전보다 줄어든다.
- 천 뒤쪽의 spotlight/cone이 눈에 띄게 감쇠된다.
- 바닥 spotlight 중심 주변에 부드러운 glow가 생긴다.
- 기존 PBD simulation과 ImGui 조작이 유지된다.

## 예상 한계

- triangle sorting은 교차하는 삼각형을 완전히 해결하지 못한다.
- translucent shadow map은 cloth 한 겹을 기준으로 한 근사이므로, 여러 겹이 겹친 투과율 누적은 정확하지 않다.
- depth bias가 너무 크면 light leaking이 생기고, 너무 작으면 self-shadow acne가 생긴다.
- floor scattering은 실제 participating media가 아니라 shader 기반 fake glow이다.
- additive light cone은 여전히 view angle에 따라 mesh 표면이 보일 수 있다.

이 한계는 실패가 아니라 프로젝트 범위 내에서 선택한 근사 방식으로 발표한다.

## Claude opus 리뷰 절차

구현 및 문서 작성 후 다음 명령으로 Claude `opus` 리뷰를 요청한다.

```powershell
claude -p --model opus --permission-mode plan --allowedTools "Read,Glob,Grep" --add-dir "C:\Sjy_Folder\ComputerGraphics\Final_project" "C++ OpenGL 프로젝트 코드 리뷰를 해줘. 범위는 반투명 겹침 개선 계획, spotlight cloth attenuation 계획, floor scattering/glow 계획, 그리고 unexpected findings 문서화 방식이다. 원인 분석이 틀렸을 가능성, OpenGL depth/blending 상태, shader/FBO 설계, 발표용 설명 가능성을 심각도순으로 검토해줘."
```

리뷰에서 다음 항목이 지적되면 반드시 반영한다.

- 원인 분석 오류
- OpenGL depth/blending state 설계 오류
- FBO/depth texture 설계 오류
- shader uniform 누락 가능성
- 구현 범위가 프로젝트 제한 조건을 벗어나는 부분
- 발표 설명에서 오해를 부를 수 있는 표현

## Claude opus 1차 리뷰 반영 사항

문서 작성 직후 Claude `opus`로 압축 설계 리뷰를 수행했고, 다음 항목을 계획에 반영했다.

- triangle sorting 기준을 camera forward dot product와 triangle centroid로 명확히 했다.
- 기본 cloth 삼각형 수 `1280`개와 발표용 권장 상한 `10,000` triangles 이하를 명시했다.
- translucent shadow map이 single-layer approximation임을 명시했다.
- depth bias 기본값을 `0.015`에서 `0.003`으로 낮추고, `glPolygonOffset(1.0, 1.0)` 사용을 계획에 추가했다.
- target render order에서 sorted cloth 이후 light cone additive pass를 수행한다고 명확히 했다.
- floor glow falloff를 `exp(-k * r^2)` 형태로 구체화했다.
- back face pass에서도 `gl_FrontFacing` 기반 normal flip이 필요함을 명시했다.

## 커밋 기준

문서만 추가하는 경우:

```text
v1.0.2: 렌더링 오류 개선 분석과 계획 문서 추가
```

구현까지 완료하는 경우:

```text
v1.1.0: 반투명 겹침과 조명 산란 개선
```
