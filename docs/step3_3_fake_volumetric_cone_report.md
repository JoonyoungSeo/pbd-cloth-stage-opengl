# Step 3.3 Fake Volumetric Light Cone 구현 보고서

## 목표

이번 단계의 목표는 실제 volumetric fog를 구현하지 않고도 무대 조명이 공기 중에 퍼지는 느낌을 시각적으로 보여주는 것이다. 프로젝트 제한 조건에 맞추어 투명 cone mesh를 만들고 additive blending으로 렌더링했다.

## 구현 항목

- `StageRenderer`에 static light cone mesh 추가
  - apex: spotlight 위치 근처
  - base ring: stage floor 근처
  - 40 segment side triangle mesh
- `light_cone.vert`, `light_cone.frag` 추가
- additive blending 적용
  - `glBlendFunc(GL_SRC_ALPHA, GL_ONE)`
  - `glDepthMask(GL_FALSE)`
  - draw 이후 depth mask와 blend state 원복
- ImGui UI 추가
  - light cone on/off
  - cone alpha
  - cone intensity

## 기본값

| 항목 | 기본값 | 이유 |
| --- | ---: | --- |
| Light Cone | on | 무대 조명 효과가 기본 장면에서 바로 보이도록 했다. |
| Cone Alpha | `0.16` | cone surface가 너무 두껍게 보이지 않으면서 어두운 배경에서는 충분히 보이는 값이다. |
| Cone Intensity | `1.15` | 발광선과 rim light를 압도하지 않고 spotlight 방향성을 보조한다. |
| Cone Segments | `40` | 원형 base가 각져 보이지 않으면서 정점 수가 작아 CPU/GPU 부담이 낮다. |

## 렌더링 순서

1. stage floor
2. emissive floor strips
3. fake volumetric light cone
4. transparent cloth
5. ImGui overlay

cone은 additive blending을 사용하므로 opaque stage 요소 뒤에 그리고, transparent cloth보다 먼저 그린다. cloth가 cone 위에 합성되면서 무대 조명 속에 천이 놓인 듯한 결과를 만든다.

## 비교 실험으로 보여줄 수 있는 항목

1. light cone off/on
2. cone alpha `0.05 / 0.16 / 0.30`
3. cone intensity `0.5 / 1.15 / 2.0`
4. rim light + cone 조합과 cone 단독 비교

## 한계

이 구현은 실제 volumetric scattering, participating media, ray marching이 아니다. cone mesh 표면을 투명하게 더하는 fake volumetric 방식이므로 시점과 geometry 교차에 따라 실제 안개와 다른 artifact가 생길 수 있다. 다만 기말 프로젝트 범위에서는 "진짜 volumetric fog 풀 구현 제외" 조건에 맞는 적절한 시각적 근사다.

## 다음 TODO

- 최종 비교 프리셋 정리
- 발표용 실험 체크리스트 문서 작성
- 추가 제안 사항 문서 작성
