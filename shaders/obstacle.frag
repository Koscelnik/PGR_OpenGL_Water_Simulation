#version 410 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vLocalPos;

uniform vec3 uCameraPos;
uniform vec3 uLightDir;
uniform vec3 uBlockColor;
uniform float uIsSelected;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightDir);
    vec3 V = normalize(uCameraPos - vWorldPos);

    // Bevel / edge definition: cubes are defined on [-0.5, 0.5]^3
    vec3 edgeDist = abs(vLocalPos);
    float edge = max(edgeDist.x, max(edgeDist.y, edgeDist.z));
    float border = smoothstep(0.44, 0.49, edge);
    vec3 baseCol = mix(uBlockColor, uBlockColor * 1.35, border);

    // Subtle edge glow / tint if block is selected
    if (uIsSelected > 0.5) {
        vec3 selectCol = vec3(1.0, 0.72, 0.2);
        baseCol = mix(baseCol, selectCol, 0.35 + 0.5 * border);
    }

    // Blinn-Phong lighting
    float diff = max(dot(N, L), 0.0);
    vec3 H = normalize(L + V);
    float spec = pow(max(dot(N, H), 0.0), 32.0);

    vec3 ambient = 0.28 * baseCol;
    vec3 diffuse = 0.72 * diff * baseCol;
    vec3 specular = 0.25 * spec * vec3(1.0);

    FragColor = vec4(ambient + diffuse + specular, 1.0);
}
