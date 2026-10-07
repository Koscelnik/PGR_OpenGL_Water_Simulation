#version 410 core

in vec3  vWorldPos;
in vec3  vNormal;
in float vHeight;

uniform vec3  uCameraPos;
uniform vec3  uLightDir;
uniform vec3  uWaterColor;
uniform vec3  uSpecularColor;
uniform float uAmbientStrength;
uniform float uSpecularPower;
uniform float uHeightMin;
uniform float uHeightMax;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightDir);
    vec3 V = normalize(uCameraPos - vWorldPos);

    // Height-based color gradient
    float t = clamp((vHeight - uHeightMin) / max(uHeightMax - uHeightMin, 0.001), 0.0, 1.0);
    vec3 deepColor    = uWaterColor * 0.6;
    vec3 shallowColor = uWaterColor * 1.4;
    vec3 baseColor    = mix(deepColor, shallowColor, t);

    // Ambient
    vec3 ambient = uAmbientStrength * baseColor;

    // Diffuse (Lambert)
    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = diff * baseColor;

    // Specular (Blinn-Phong)
    vec3 H = normalize(L + V);
    float spec = pow(max(dot(N, H), 0.0), uSpecularPower);
    vec3 specular = spec * uSpecularColor;

    FragColor = vec4(ambient + diffuse + specular, 0.92);
}
