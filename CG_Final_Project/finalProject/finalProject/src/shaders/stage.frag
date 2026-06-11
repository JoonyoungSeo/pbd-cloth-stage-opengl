#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uSpotPosition;
uniform vec3 uSpotDirection;
uniform vec3 uSpotColor;
uniform float uSpotIntensity;
uniform float uSpotInnerCutoff;
uniform float uSpotOuterCutoff;
uniform float uSpotLightEnabled;

out vec4 FragColor;

void main()
{
    vec3 normal = normalize(vNormal);
    vec3 toLight = uSpotPosition - vWorldPos;
    float distanceToLight = length(toLight);
    vec3 lightDir = normalize(toLight);

    vec3 coneDir = normalize(uSpotDirection);
    float theta = dot(normalize(vWorldPos - uSpotPosition), coneDir);
    float cone = smoothstep(uSpotOuterCutoff, uSpotInnerCutoff, theta);
    float diffuse = max(dot(normal, lightDir), 0.0);
    float attenuation = 1.0 / (1.0 + 0.10 * distanceToLight + 0.035 * distanceToLight * distanceToLight);

    vec3 ambient = vColor * 0.20;
    vec3 spot = uSpotColor * diffuse * cone * attenuation * uSpotIntensity * uSpotLightEnabled;
    vec3 color = ambient + vColor * spot;

    FragColor = vec4(color, 1.0);
}
