#version 330 core

in vec3 vWorldPos;
in vec3 vColor;

uniform float uConeAlpha;
uniform float uConeIntensity;

out vec4 FragColor;

void main()
{
    float floorFade = smoothstep(-1.08, -0.25, vWorldPos.y);
    float topFade = 1.0 - smoothstep(2.7, 3.2, vWorldPos.y);
    float alpha = clamp(uConeAlpha * floorFade * topFade, 0.0, 1.0);
    vec3 color = vColor * uConeIntensity;

    FragColor = vec4(color, alpha);
}
