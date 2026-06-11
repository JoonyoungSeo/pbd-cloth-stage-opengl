# Step 2.2 Wind Force Report

## 목적

Step 2.2에서는 정적인 중력 처짐에 바람을 추가해 천이 무대 위에서 흔들리는 느낌을 만들었다. 아직 ImGui UI 전 단계이므로, 기본값은 코드에 직접 설정했다.

## 구현 방식

wind force는 `Cloth::applyWindForces(float dt)`에서 particle velocity에 더한다.

```cpp
particle.velocity += baseWind * exposure * dt;
```

핵심 요소:

- `windDirection_`: 바람의 기준 방향
- `windStrength_`: 바람 세기
- `gust`: 시간에 따라 변하는 바람 세기
- `exposure`: vertex normal과 wind direction의 내적으로 계산한 노출도

고정된 힘만 주면 천 전체가 한쪽으로 밀려 단조로워진다. 그래서 `sin` 기반 gust를 섞어 약한 강약 변화를 만들었다.

## 기본값

```cpp
windDirection_ = normalize(vec3(0.65, 0.12, 0.75));
windStrength_ = 2.4f;
```

## 값 선택 이유

### windDirection = `(0.65, 0.12, 0.75)` normalized

천은 X-Z 평면 방향으로 세워져 있고 위쪽 edge가 고정되어 있다. 바람이 완전히 정면이나 완전히 옆면에서만 불면 움직임이 단조롭다. X와 Z 성분을 섞고 Y 성분을 조금만 넣어, 천이 옆으로도 흔들리고 앞뒤로도 출렁이게 했다.

### windStrength = `2.4`

중력은 이미 큰 외력으로 작동한다. wind strength가 너무 작으면 변화가 거의 보이지 않고, 너무 크면 structural/shear constraint가 따라가기 전에 천이 과하게 밀린다. `2.4`는 현재 튜닝값 `solverIterations=12`, `damping=0.990`에서 흔들림이 보이지만 수치적으로 폭발하지 않는 중간값이다.

### gust

```cpp
0.65 + 0.25 * sin(t * 1.7) + 0.10 * sin(t * 4.3)
```

두 개의 주파수를 섞어 반복이 너무 규칙적으로 보이지 않게 했다. 평균값은 양수이므로 바람 방향이 갑자기 뒤집히지 않고, 세기만 부드럽게 변한다.

### exposure

```cpp
0.35 + 0.65 * abs(dot(normal, windDirection))
```

천 표면이 바람을 얼마나 받는지 normal을 이용해 반영했다. 최소값 `0.35`를 둔 이유는 천이 완전히 옆을 보고 있을 때도 약간의 난류성 움직임을 유지하기 위해서다.

## 다음 단계

wind force 이후에는 floor/sphere collision을 추가하는 것이 자연스럽다. wind가 천을 더 크게 흔들기 때문에 collision projection이 들어가면 발표에서 물리 효과를 더 잘 보여줄 수 있다.
