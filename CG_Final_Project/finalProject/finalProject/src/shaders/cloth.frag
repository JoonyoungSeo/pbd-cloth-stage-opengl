#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;

uniform vec3 uViewPos;
uniform vec3 uLightDir;
uniform vec3 uBaseColor;

out vec4 FragColor;

void main()
{
    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(-uLightDir);
    vec3 viewDir = normalize(uViewPos - vWorldPos);

    float diffuse = max(dot(normal, lightDir), 0.0);
    float backDiffuse = max(dot(-normal, lightDir), 0.0) * 0.35;
    float fresnel = pow(1.0 - abs(dot(normal, viewDir)), 2.0);

    float lighting = 0.18 + diffuse * 0.85 + backDiffuse;
    vec3 lit = uBaseColor * lighting;
    vec3 rimPreview = vec3(0.35, 0.55, 0.9) * fresnel * 0.25;

    FragColor = vec4(lit + rimPreview, 1.0);
}
