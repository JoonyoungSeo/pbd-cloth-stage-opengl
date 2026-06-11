#version 330 core

in vec3 vColor;

uniform float uEmissionIntensity;

out vec4 FragColor;

void main()
{
    FragColor = vec4(vColor * uEmissionIntensity, 1.0);
}
