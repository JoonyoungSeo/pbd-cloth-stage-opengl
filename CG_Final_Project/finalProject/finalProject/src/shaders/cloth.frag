#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;

uniform vec3 uViewPos;
uniform vec3 uLightDir;
uniform vec3 uBaseColor;
uniform float uOpacity;
uniform float uRimLightEnabled;
uniform float uRimPower;
uniform float uRimIntensity;

out vec4 FragColor;

void main()
{
    vec3 normal = normalize(vNormal);
    vec3 surfaceNormal = gl_FrontFacing ? normal : -normal;
    vec3 lightDir = normalize(-uLightDir);
    vec3 viewDir = normalize(uViewPos - vWorldPos);

    float diffuse = max(dot(surfaceNormal, lightDir), 0.0);
    float wrapDiffuse = max(dot(surfaceNormal, lightDir) * 0.5 + 0.5, 0.0) * 0.22;
    float rim = pow(clamp(1.0 - abs(dot(surfaceNormal, viewDir)), 0.0, 1.0), uRimPower);

    float lighting = 0.16 + diffuse * 0.78 + wrapDiffuse;
    vec3 lit = uBaseColor * lighting;
    vec3 rimLight = vec3(0.45, 0.72, 1.0) * rim * uRimIntensity * uRimLightEnabled;

    FragColor = vec4(lit + rimLight, clamp(uOpacity, 0.0, 1.0));
}
