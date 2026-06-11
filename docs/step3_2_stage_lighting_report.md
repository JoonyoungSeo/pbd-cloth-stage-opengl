# Step 3.2 Stage Floor, Spotlight, Emissive Strip 구현 보고서

## 목표

이번 단계의 목표는 움직이는 반투명 cloth를 단순 배경 위에 놓는 상태에서 벗어나, 가상 콘서트 무대처럼 보이는 최소 조명 환경을 추가하는 것이다. 아직 volumetric cone은 구현하지 않았고, 바닥/스포트라이트/발광 라인을 먼저 분리된 렌더링 모듈로 구성했다.

## 구현 항목

- `StageRenderer` 추가
  - stage floor mesh
  - emissive floor strip mesh
  - static VAO/VBO/EBO 관리
- `stage.vert`, `stage.frag` 추가
  - floor 전용 spotlight 조명
  - inner/outer cutoff 기반 soft cone
  - distance attenuation
- `emissive.vert`, `emissive.frag` 추가
  - floor light strip 발광 색상 출력
- ImGui UI 추가
  - spotlight on/off
  - spotlight intensity
  - line emission intensity

## 기본값

| 항목 | 기본값 | 이유 |
| --- | ---: | --- |
| Spotlight | on | 어두운 배경에서 floor와 cloth 위치 관계를 읽기 쉽게 한다. |
| Spot Intensity | `4.2` | stage floor가 과하게 하얗게 뜨지 않으면서 spotlight 중심부가 보이는 값이다. |
| Inner Cutoff | `18 deg` | 좁은 주광 영역을 만들어 무대 조명처럼 보이게 한다. |
| Outer Cutoff | `32 deg` | 가장자리를 부드럽게 감쇠시켜 hard edge를 피한다. |
| Line Emission | `1.35` | 발광선이 보이지만 반투명 cloth rim light를 압도하지 않는 값이다. |

## 렌더링 순서

1. stage floor
2. emissive floor strips
3. transparent cloth
4. ImGui overlay

투명 cloth가 floor 위에 자연스럽게 합성되도록 stage geometry를 먼저 그린다. cloth는 기존 Step 3.1의 depth write/blending 설정을 그대로 사용한다.

## 비교 실험으로 보여줄 수 있는 항목

1. spotlight on/off
2. spotlight intensity `0 / 4.2 / 8.0`
3. emissive line intensity `0 / 1.35 / 2.5`
4. transparent cloth와 stage lighting의 조합

## 다음 TODO

- fake volumetric light cone mesh 추가
- additive blending 기반 cone 렌더링
- cone on/off 및 cone intensity UI 추가
- 필요하면 spotlight 방향/색상 UI 확장
