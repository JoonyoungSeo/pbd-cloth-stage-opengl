#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uSpotPosition;
uniform vec3 uSpotDirection;
uniform vec3 uSpotTarget;
uniform vec3 uSpotColor;
uniform float uSpotIntensity;
uniform float uSpotInnerCutoff;
uniform float uSpotOuterCutoff;
uniform float uSpotEdgePower;
uniform float uSpotLightEnabled;
uniform float uFloorScatterEnabled;
uniform float uFloorScatterIntensity;
uniform float uFloorScatterFalloff;

out vec4 FragColor;

void main()
{
    vec3 normal = normalize(vNormal);
    vec3 toLight = uSpotPosition - vWorldPos;
    float distanceToLight = length(toLight);
    vec3 lightDir = normalize(toLight);

    vec3 coneDir = normalize(uSpotDirection);
    float theta = dot(normalize(vWorldPos - uSpotPosition), coneDir);
    float rawCone = smoothstep(uSpotOuterCutoff, uSpotInnerCutoff, theta);
    float cone = pow(clamp(rawCone, 0.0, 1.0), max(uSpotEdgePower, 0.05));
    float diffuse = max(dot(normal, lightDir), 0.0);
    float attenuation = 1.0 / (1.0 + 0.10 * distanceToLight + 0.035 * distanceToLight * distanceToLight);

    vec3 ambient = vColor * 0.40;
    vec3 spot = uSpotColor * diffuse * cone * attenuation * uSpotIntensity * uSpotLightEnabled;
    float floorDistance = length(vWorldPos.xz - uSpotTarget.xz);
    float scatterFalloff = exp(-uFloorScatterFalloff * floorDistance * floorDistance);
    float grazingBoost = smoothstep(0.10, 0.65, 1.0 - abs(normal.y));
    float floorScatter = scatterFalloff
        * cone
        * attenuation
        * (0.65 + grazingBoost)
        * uFloorScatterIntensity
        * uSpotLightEnabled
        * uFloorScatterEnabled;

    vec3 color = ambient + vColor * spot + uSpotColor * floorScatter;

    FragColor = vec4(color, 1.0);
}
