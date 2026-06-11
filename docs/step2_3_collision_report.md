# Step 2.3 Collision Report

## 목적

Step 2.3에서는 PBD cloth가 floor와 sphere에 충돌하도록 만들었다. 이 단계는 발표에서 "collision object 유무 비교"를 보여주기 위한 기반이다.

## 구현 위치

collision은 `Cloth::step(float dt)`에서 constraint solver 이후, velocity update 이전에 수행한다.

```cpp
applyForces(dt);
predictPositions(dt);
solveConstraints();
solveCollisions();
updateVelocities(dt);
```

이 순서를 선택한 이유는 PBD에서 collision도 위치 보정 projection으로 볼 수 있기 때문이다. collision으로 바뀐 위치를 기준으로 velocity를 다시 계산하므로, 충돌 후 속도가 다음 프레임에 반영된다.

## Floor Collision

기본값:

```cpp
floorCollisionEnabled_ = true;
floorHeight_ = -1.05f;
collisionOffset_ = 0.015f;
```

처리 방식:

```cpp
if (particle.position.y < floorHeight + collisionOffset)
    particle.position.y = floorHeight + collisionOffset;
```

floor는 가장 단순한 plane projection이다. `collisionOffset`은 천이 표면에 정확히 붙으면서 생길 수 있는 z-fighting 느낌이나 반복적인 침투를 줄이기 위한 작은 여유값이다.

## Sphere Collision

기본값:

```cpp
sphereCollisionEnabled_ = true;
sphereCenter_ = vec3(0.0, -0.35, -1.35);
sphereRadius_ = 0.55f;
collisionOffset_ = 0.015f;
```

처리 방식:

1. particle에서 sphere center까지의 offset을 구한다.
2. 거리가 `sphereRadius + collisionOffset`보다 작으면 sphere 바깥 표면으로 projection한다.
3. particle이 sphere center와 거의 같은 위치에 있으면 위쪽 방향으로 밀어낸다.

## 값 선택 이유

### floorHeight = `-1.05`

천의 top edge는 `y = 1.15`에 고정되어 있고 cloth height는 `2.5`다. wind와 gravity가 적용되면 하단이 충분히 내려가므로, floor를 `-1.05`에 두면 천이 바닥 근처에서 걸리는 장면을 확인할 수 있다.

### sphereCenter = `(0.0, -0.35, -1.35)`

천은 초기 상태에서 `z = 0`부터 `z = -2.5`까지 내려간다. sphere를 중앙 x, 중간 z, 낮은 y에 두면 cloth가 아래로 처지는 과정에서 sphere 위에 자연스럽게 걸린다.

### sphereRadius = `0.55`

너무 작은 sphere는 충돌 효과가 잘 보이지 않고, 너무 큰 sphere는 천 전체를 과하게 밀어낸다. `0.55`는 4.0 x 2.5 cloth에서 국소적인 볼록함을 만들기에 적당한 크기다.

## 현재 한계

- collision object를 아직 렌더링하지 않는다.
- friction은 구현하지 않았다.
- collision on/off UI는 아직 없다.

다음 렌더링 단계에서 floor와 sphere mesh를 시각화하면 충돌 결과를 발표에서 더 명확하게 보여줄 수 있다.
