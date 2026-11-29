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

uniform float uTime;
uniform float uRippleStrength;
uniform float uRippleScale;
uniform float uFoamThreshold;
uniform float uFoamIntensity;
uniform vec3  uFoamColor;

out vec4 FragColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);

    float a = hash21(i + vec2(0.0, 0.0));
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));

    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

// Lacy frothy cellular/FBM foam pattern
float computeFoamPattern(vec2 xz, float time) {
    float n1 = valueNoise(xz * 1.6 + vec2( time * 0.25, -time * 0.18));
    float n2 = valueNoise(xz * 3.8 + vec2(-time * 0.42,  time * 0.31));
    float n3 = valueNoise(xz * 8.5 + vec2( time * 0.65,  time * 0.55));
    float fbm = n1 * 0.52 + n2 * 0.32 + n3 * 0.16;
    return smoothstep(0.26, 0.78, fbm);
}

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightDir);
    vec3 V = normalize(uCameraPos - vWorldPos);

    // Height-based base shading
    float t = clamp((vHeight - uHeightMin) / max(uHeightMax - uHeightMin, 0.001), 0.0, 1.0);
    vec3 deepColor    = uWaterColor * 0.55;
    vec3 shallowColor = uWaterColor * 1.38;
    vec3 baseColor    = mix(deepColor, shallowColor, t);

    float NdotL = max(dot(N, L), 0.0);
    vec3 ambient = uAmbientStrength * baseColor;
    vec3 diffuse = NdotL * baseColor;

    vec3 H = normalize(L + V);
    float spec = pow(max(dot(N, H), 0.0), uSpecularPower);
    vec3 specular = spec * uSpecularColor;

    vec3 waterCol = ambient + diffuse + specular;

    // Fragment Shader 2: Camera-distance-invariant world-space curvature & steepness
    vec3 dNdx = dFdx(N);
    vec3 dNdy = dFdy(N);
    vec3 dPdx = dFdx(vWorldPos);
    vec3 dPdy = dFdy(vWorldPos);
    float worldCurv = length(dNdx) / max(length(dPdx), 0.003)
                    + length(dNdy) / max(length(dPdy), 0.003);

    float slope = 1.0 - clamp(N.y, 0.0, 1.0);
    float crestLift = smoothstep(0.04, 0.55, vHeight);

    float sharpness = worldCurv * 0.40 + slope * 2.4 + crestLift * 0.55;
    float foamBase = smoothstep(uFoamThreshold, uFoamThreshold + 0.50, sharpness);
    float foamPattern = computeFoamPattern(vWorldPos.xz, uTime);
    float foamMask = clamp(foamBase * foamPattern * uFoamIntensity, 0.0, 1.0);

    vec3 litFoam = uFoamColor * (0.60 + 0.40 * NdotL);
    vec3 finalCol = mix(waterCol, litFoam, foamMask);

    FragColor = vec4(finalCol, mix(0.92, 0.99, foamMask));
}
