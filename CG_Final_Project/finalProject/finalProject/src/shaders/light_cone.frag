#version 330 core

in vec3 vWorldPos;
in vec3 vColor;

uniform vec3 uViewPos;
uniform vec3 uConeApex;
uniform vec3 uConeBaseCenter;
uniform float uConeRadius;
uniform float uConeAlpha;
uniform float uConeIntensity;

out vec4 FragColor;

void main()
{
    vec3 coneAxis = normalize(uConeBaseCenter - uConeApex);
    float coneHeight = length(uConeBaseCenter - uConeApex);
    float axisDistance = dot(vWorldPos - uConeApex, coneAxis);
    float heightT = clamp(axisDistance / max(coneHeight, 0.001), 0.0, 1.0);

    float floorFade = smoothstep(0.18, 0.55, heightT);
    float topFade = 1.0 - smoothstep(0.82, 1.0, heightT);
    float middleHaze = 0.55 + 0.45 * smoothstep(0.10, 0.55, heightT);

    vec3 viewDir = normalize(uViewPos - vWorldPos);
    float sideView = 1.0 - abs(dot(viewDir, coneAxis));
    float viewFade = 0.35 + 0.65 * smoothstep(0.15, 0.95, sideView);

    vec3 radialVector = (vWorldPos - uConeApex) - coneAxis * axisDistance;
    float expectedRadius = max(heightT * uConeRadius, 0.001);
    float radialDistance = length(radialVector);
    float radialT = radialDistance / expectedRadius;
    float edgeSoftness = 0.25 + 0.75 * exp(-1.1 * radialT * radialT);
    float dust = 0.94 + 0.06 * sin(vWorldPos.x * 8.0 + vWorldPos.y * 3.0 + vWorldPos.z * 5.0);

    float alpha = clamp(
        uConeAlpha * floorFade * topFade * middleHaze * viewFade * edgeSoftness * dust,
        0.0,
        1.0);
    vec3 color = vColor * uConeIntensity * (0.80 + 0.20 * middleHaze);

    FragColor = vec4(color, alpha);
}
