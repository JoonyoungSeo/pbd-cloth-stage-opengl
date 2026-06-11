# Step 3.1 투명 천 렌더링과 림라이트 비교 구현 보고서

## 목표

이번 단계의 목표는 PBD로 움직이는 cloth mesh를 불투명 재질에서 반투명 재질로 확장하고, 발표에서 투명도와 depth write 차이, rim light on/off 차이를 즉시 비교할 수 있게 만드는 것이다.

## 구현 항목

- `glEnable(GL_BLEND)`와 `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)` 기반 alpha blending 추가
- transparent/opaque cloth mode UI 추가
- opacity UI 추가
- depth write on/off UI 추가
- rim light on/off UI 추가
- rim power, rim intensity UI 추가
- fragment shader에 `uOpacity`, `uRimLightEnabled`, `uRimPower`, `uRimIntensity` uniform 추가
- `gl_FrontFacing` 기반 double-sided 조명 보정

## 기본값

| 항목 | 기본값 | 이유 |
| --- | ---: | --- |
| Transparent Cloth | on | 프로젝트 주제가 반투명 천이므로 다음 단계부터 기본 장면 자체가 반투명 재질을 보여주도록 했다. |
| Opacity | `0.48` | mesh 구조와 뒤쪽 실루엣이 보이면서도 cloth 표면 조명이 사라지지 않는 균형값이다. |
| Depth Write | off | alpha blending에서 depth write를 끄는 일반적인 비교 기준이다. depth write on은 발표용 artifact 비교에 사용한다. |
| Rim Light | on | 어두운 무대 배경에서 천의 실루엣을 읽기 쉽게 한다. |
| Rim Power | `2.2` | 가장자리 강조가 너무 얇지 않고, cloth 표면 중앙을 과하게 밝히지 않는 값이다. |
| Rim Intensity | `0.85` | 회색 반투명 천 위에서 rim이 보이지만 기본 diffuse 조명을 압도하지 않는 값이다. |

## 비교 실험으로 보여줄 수 있는 항목

1. opaque cloth vs transparent cloth
2. opacity `0.25 / 0.48 / 0.80`
3. depth write off vs on
4. rim light off vs on
5. rim power/intensity 변화에 따른 실루엣 강조 정도

## 한계

현재 투명도 처리는 완전한 OIT가 아니다. 단일 cloth mesh를 일반 alpha blending으로 그리므로, self-overlap이나 triangle order에 따라 시각적 artifact가 남을 수 있다. 이 제한은 프로젝트 조건의 "완전한 상용 수준의 OIT 구현 제외"에 맞추어 의도적으로 단순화한 것이다.

## 다음 TODO

- 어두운 stage floor 추가
- spotlight shader/uniform 추가
- emissive floor line 또는 light strip 추가
- fake volumetric light cone mesh와 additive blending 추가
