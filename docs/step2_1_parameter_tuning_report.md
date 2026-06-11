# Step 2.1 PBD Cloth Parameter Tuning Report

## 목적

Step 2의 기본 PBD 천 시뮬레이션은 작동하지만, 기존 값은 비교 실험으로 고른 값이 아니었다. Step 2.1에서는 여러 조합을 시뮬레이션해 다음 조건을 가장 잘 만족하는 기본값을 선택했다.

- structural/shear constraint 오차가 작을 것
- 수치 폭발 없이 안정적으로 유지될 것
- 아래쪽 천이 충분히 처져 천처럼 보일 것
- 6초 시뮬레이션 후 잔류 속도가 너무 크지 않을 것

## 테스트 방법

두 단계로 테스트했다.

1. 축소 해상도 `16 x 10` cloth에서 넓은 후보군을 빠르게 탐색했다.
2. 상위 후보와 기존 기본값을 실제 기본 해상도 `32 x 20` cloth에서 다시 검증했다.

공통 시뮬레이션 조건:

- timestep: `1 / 60 s`
- simulated time: `6 s`
- pinned particles: top edge
- gravity: `(0, -9.81, 0)`
- structural stiffness: 항상 `1.0`

평가 지표:

- `struct_rms`, `struct_max`: structural constraint 상대 오차
- `shear_rms`, `shear_max`: shear constraint 상대 오차
- `bend_rms`, `bend_max`: bending constraint 상대 오차
- `bottom_sag`: top height 기준 bottom edge 평균 처짐
- `speed`: movable particles의 RMS 속도

## 후보군

1차 축소 스윕:

- solver iterations: `6`, `8`, `10`, `12`
- damping: `0.990`, `0.993`, `0.995`, `0.997`
- shear stiffness: `0.80`, `0.88`, `0.94`, `1.00`
- bending stiffness: `0.12`, `0.20`, `0.30`, `0.42`

2차 실제 해상도 검증에서는 1차 상위 후보와 기존값 주변 조합을 비교했다.

## 주요 비교 결과

| solver | damping | shear | bending | struct RMS | struct max | shear RMS | bottom sag | speed | 평가 |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 8 | 0.995 | 0.90 | 0.25 | 0.11336 | 0.36947 | 0.01210 | 2.37214 | 0.94686 | 기존값. 반복 수 부족으로 structural stretch가 큼 |
| 10 | 0.995 | 0.88 | 0.25 | 0.01570 | 0.04381 | 0.00648 | 2.35884 | 0.99646 | 안정적이나 12회 반복보다 오차가 큼 |
| 12 | 0.997 | 0.80 | 0.20 | 0.01281 | 0.03943 | 0.00702 | 2.22945 | 1.24582 | 오차는 작지만 잔류 속도가 큼 |
| 16 | 0.995 | 0.80 | 0.20 | 0.00816 | 0.03465 | 0.00495 | 2.37645 | 1.03124 | 오차는 작지만 계산 비용이 큼 |
| 12 | 0.990 | 0.88 | 0.25 | 0.00989 | 0.04164 | 0.00635 | 2.48230 | 0.61547 | 선택값. 오차, 안정성, 움직임 감쇠의 균형이 가장 좋음 |

## 최종 선택값

```cpp
solverIterations_ = 12;
damping_ = 0.990f;
structuralStiffness_ = 1.0f;
shearStiffness_ = 0.88f;
bendingStiffness_ = 0.25f;
```

## 선택 이유

### solverIterations = 12

기존 `8`회 반복은 빠르지만 실제 해상도에서 structural max error가 약 `0.369`까지 커졌다. `12`회는 structural RMS error를 `0.00989`까지 낮추면서, `16`회보다 계산 비용이 낮다. 발표용 MVP에서는 품질과 성능의 균형이 좋아 `12`회를 기본값으로 선택했다.

### damping = 0.990

`0.997`은 천이 오래 흔들려 동적인 느낌은 좋지만, 6초 후 RMS speed가 `1.24582`로 컸다. `0.990`은 RMS speed를 `0.61547`까지 낮춰 화면에서 덜 산만하고 안정적인 curtain motion을 만든다. 너무 빨리 멈추는 값은 아니면서 잔류 진동을 줄이는 값이라 선택했다.

### structuralStiffness = 1.0

structural constraint는 천의 가로/세로 edge 길이를 유지하는 핵심 제약이다. 이 값이 낮으면 천이 고무처럼 늘어나므로, PBD solver 안에서는 최대 강성인 `1.0`으로 유지한다.

### shearStiffness = 0.88

`0.90` 이상은 대각선 형태를 강하게 고정해 천이 다소 판처럼 버티는 경향이 있다. `0.80`은 부드럽지만 shape 유지력이 줄어든다. `0.88`은 shear RMS error가 낮고, structural 안정성도 좋아서 기본값으로 선택했다.

### bendingStiffness = 0.25

bending은 천의 접힘 저항을 표현한다. `0.20`은 더 부드럽지만 형태가 쉽게 접히고, `0.42`는 천이 빳빳하게 보인다. `0.25`는 structural/shear 안정성을 해치지 않으면서 충분히 접히는 값을 제공한다.

## 결론

Step 2.1 기본값은 `12 / 0.990 / 1.0 / 0.88 / 0.25`로 확정한다. 이 값은 기존값보다 structural stretch를 크게 줄이고, 잔류 흔들림도 낮추며, 아래쪽 천이 충분히 처지는 결과를 만든다.
