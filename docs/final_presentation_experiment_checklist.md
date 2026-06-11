# 최종 발표 비교 실험 체크리스트

## 목표

발표에서는 단순히 예쁜 장면을 보여주는 것이 아니라, 직접 구현한 PBD 알고리즘과 렌더링 파라미터 변화가 결과에 어떤 영향을 주는지 보여준다. 아래 순서대로 시연하면 물리 구현, 투명 렌더링, 무대 조명 효과가 단계적으로 드러난다.

## 실행 전 확인

- `x64 Debug` 빌드 성공
- 실행 후 OpenGL 창이 3초 이상 유지됨
- ImGui 패널 표시
- 천 mesh가 중력, 바람, collision에 반응
- 오른쪽 마우스 드래그로 카메라 회전 가능
- `W/A/S/D`로 카메라 이동 가능

## 실험 1. Solver Iteration 비교

| 값 | 예상 결과 | 발표 포인트 |
| ---: | --- | --- |
| `1` | constraint가 약하게 풀려 천이 많이 늘어짐 | PBD 반복 횟수가 안정성과 stiffness에 영향을 준다. |
| `5` | 늘어짐이 줄고 cloth 형태가 안정됨 | 적당한 반복으로 천답게 보이기 시작한다. |
| `12` | 현재 기본값, 안정성과 비용 균형 | Step 2.1 튜닝 결과로 선택한 기본값이다. |
| `20+` | 더 단단하지만 비용 증가 | 반복 횟수 증가가 항상 시각적으로 큰 이득을 주지는 않는다. |

## 실험 2. Wind Strength 비교

| 값 | 예상 결과 | 발표 포인트 |
| ---: | --- | --- |
| `0.0` | 중력과 collision 중심의 움직임 | 외력 없는 기준 장면이다. |
| `2.4` | 기본 gust 기반 흔들림 | normal 노출도와 시간 기반 gust가 적용된다. |
| `5.0+` | 강한 펄럭임 | wind force가 cloth motion에 직접 영향을 준다. |

## 실험 3. Collision Object 비교

- `Floor Collision`: off/on
- `Sphere Collision`: off/on

발표 포인트:

- floor collision을 끄면 천이 아래로 계속 내려간다.
- sphere collision을 켜면 천이 장애물 표면을 따라 밀려난다.
- PBD constraint solve 이후 collision projection을 수행한다.

## 실험 4. Opaque vs Transparent Cloth

| 설정 | 예상 결과 | 발표 포인트 |
| --- | --- | --- |
| Transparent Cloth off | 불투명 회색 천 | geometry와 PBD 움직임 확인 기준이다. |
| Transparent Cloth on, opacity `0.48` | 뒤쪽 실루엣과 조명이 보임 | alpha blending 기반 반투명 재질이다. |
| opacity `0.25` | 더 얇고 가벼운 느낌 | 투명도가 지나치면 표면 조명이 약해진다. |

## 실험 5. Depth Write 비교

| 설정 | 예상 결과 | 발표 포인트 |
| --- | --- | --- |
| Depth Write off | 반투명 합성이 비교적 자연스러움 | 일반 alpha blending에서 자주 쓰는 설정이다. |
| Depth Write on | self-overlap artifact가 더 잘 보임 | 완전한 OIT가 없을 때 생기는 한계를 설명한다. |

## 실험 6. Rim Light 비교

| 설정 | 예상 결과 | 발표 포인트 |
| --- | --- | --- |
| Rim Light off | 표면 diffuse 중심 | 천 실루엣이 배경에 묻힐 수 있다. |
| Rim Light on | 가장자리 강조 | `1 - abs(dot(normal, viewDir))` 기반 Fresnel/rim 효과다. |
| Rim Intensity 증가 | 무대 역광 느낌 강화 | 가상 콘서트 조명 스타일에 가깝다. |

## 실험 7. Stage Lighting 비교

| 설정 | 예상 결과 | 발표 포인트 |
| --- | --- | --- |
| Spotlight off | floor가 어둡게 유지됨 | spotlight 기여도를 분리해서 볼 수 있다. |
| Spotlight on | floor 중심부가 밝아짐 | inner/outer cutoff와 attenuation을 사용한다. |
| Line Emission 조절 | 발광 라인 강도 변화 | stage light strip의 emissive 렌더링이다. |

## 실험 8. Fake Volumetric Light Cone 비교

| 설정 | 예상 결과 | 발표 포인트 |
| --- | --- | --- |
| Light Cone off | 일반 spotlight 장면 | 기준 장면이다. |
| Light Cone on | 빛 기둥이 보임 | transparent cone mesh + additive blending이다. |
| Cone Alpha/Intensity 증가 | 산란감 강화 | 실제 volumetric fog가 아니라 근사임을 설명한다. |

## 마무리 설명 순서

1. CPU PBD가 particle position을 계산한다.
2. constraint solver가 structural/shear/bending distance constraint를 반복해서 푼다.
3. collision projection이 floor/sphere penetration을 보정한다.
4. updated particle positions와 recalculated normals를 VBO에 매 프레임 업로드한다.
5. OpenGL은 이 결과를 반투명 천, 림라이트, 무대 조명과 함께 렌더링한다.
