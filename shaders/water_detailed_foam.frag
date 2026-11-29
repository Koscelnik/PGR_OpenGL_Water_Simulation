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
    p = fract(p * vec2(127.1, 311.7));
    p += dot(p, p + 34.53);
    return fract(p.x * p.y);
}

vec3 valueNoiseGrad(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);

    vec2 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    vec2 du = 30.0 * f * f * (f * (f - 2.0) + 1.0);

    float a = hash21(i + vec2(0.0, 0.0));
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));

    float k0 = a;
    float k1 = b - a;
    float k2 = c - a;
    float k3 = a - b - c + d;

    return vec3(
        k0 + k1 * u.x + k2 * u.y + k3 * u.x * u.y,
        du.x * (k1 + k3 * u.y),
        du.y * (k2 + k3 * u.x)
    );
}

vec2 computeFakeMicroRippleGrad(vec2 xz, float time, float scale) {
    vec2 p = xz * scale;
    vec2 grad = vec2(0.0);

    const vec2 dirs[4] = vec2[4](
        vec2( 0.88,  0.47),
        vec2(-0.61,  0.79),
        vec2( 0.31, -0.95),
        vec2(-0.92, -0.39)
    );
    const float freqs[4]  = float[4](2.4, 4.1, 6.7, 10.3);
    const float speeds[4] = float[4](2.2, 3.1, 4.0, 5.2);
    const float amps[4]   = float[4](0.045, 0.032, 0.022, 0.014);

    for (int i = 0; i < 4; ++i) {
        float phase = dot(p, dirs[i]) * freqs[i] - time * speeds[i];
        grad += dirs[i] * (cos(phase) * freqs[i] * amps[i]);
    }

    vec3 n1 = valueNoiseGrad(p * 1.15 + vec2( time * 0.65,  time * 0.42));
    vec3 n2 = valueNoiseGrad(p * 2.85 + vec2(-time * 0.85,  time * 0.60));
    grad += (n1.yz * 0.38 + n2.yz * 0.24);
    return grad;
}

float computeFoamPattern(vec2 xz, float time) {
    float n1 = valueNoiseGrad(xz * 1.6 + vec2( time * 0.25, -time * 0.18)).x;
    float n2 = valueNoiseGrad(xz * 3.8 + vec2(-time * 0.42,  time * 0.31)).x;
    float n3 = valueNoiseGrad(xz * 8.5 + vec2( time * 0.65,  time * 0.55)).x;
    float fbm = n1 * 0.52 + n2 * 0.32 + n3 * 0.16;
    return smoothstep(0.26, 0.78, fbm);
}

void main() {
    vec3 toCam = uCameraPos - vWorldPos;
    float dist = length(toCam);
    vec3 V = toCam / max(dist, 0.0001);
    vec3 L = normalize(uLightDir);
    vec3 geomN = normalize(vNormal);

    // 1. Fake micro-ripples
    float detailFade = 1.0 - smoothstep(40.0, 180.0, dist);
    vec2 rippleGrad = computeFakeMicroRippleGrad(vWorldPos.xz, uTime, max(uRippleScale, 0.1));
    vec3 N = normalize(geomN + vec3(-rippleGrad.x, 0.0, -rippleGrad.y) * (uRippleStrength * detailFade));

    // Base water shading + Fresnel
    float t = clamp((vHeight - uHeightMin) / max(uHeightMax - uHeightMin, 0.001), 0.0, 1.0);
    vec3 deepColor    = uWaterColor * 0.48;
    vec3 shallowColor = uWaterColor * 1.40;
    vec3 baseColor    = mix(deepColor, shallowColor, t);

    float NdotL = max(dot(N, L), 0.0);
    vec3 bodyCol = baseColor * (uAmbientStrength + 0.85 * NdotL);

    float NdotV = max(dot(N, V), 0.001);
    float fresnel = 0.03 + 0.97 * pow(1.0 - NdotV, 5.0);
    vec3 R = reflect(-V, N);
    vec3 skyReflect = mix(vec3(0.55, 0.72, 0.88), vec3(0.14, 0.34, 0.66), clamp(max(R.y, 0.0), 0.0, 1.0));

    vec3 H = normalize(L + V);
    float NdotH = max(dot(N, H), 0.0);
    float specBroad   = pow(NdotH, max(uSpecularPower * 0.6, 8.0)) * 0.35;
    float specSparkle = pow(NdotH, max(uSpecularPower * 4.5, 180.0)) * 1.65;
    vec3 waterCol = mix(bodyCol, skyReflect, fresnel * 0.82) + (specBroad + specSparkle) * uSpecularColor;

    // 2. Sharp-wave white foam (using geometric normal curvature so micro-ripples don't cause noisy foam everywhere)
    vec3 dNdx = dFdx(geomN);
    vec3 dNdy = dFdy(geomN);
    vec3 dPdx = dFdx(vWorldPos);
    vec3 dPdy = dFdy(vWorldPos);
    float worldCurv = length(dNdx) / max(length(dPdx), 0.003)
                    + length(dNdy) / max(length(dPdy), 0.003);

    float slope = 1.0 - clamp(geomN.y, 0.0, 1.0);
    float crestLift = smoothstep(0.04, 0.55, vHeight);

    float sharpness = worldCurv * 0.40 + slope * 2.4 + crestLift * 0.55;
    float foamBase = smoothstep(uFoamThreshold, uFoamThreshold + 0.50, sharpness);
    float foamPattern = computeFoamPattern(vWorldPos.xz, uTime);
    float foamMask = clamp(foamBase * foamPattern * uFoamIntensity, 0.0, 1.0);

    vec3 litFoam = uFoamColor * (0.60 + 0.40 * NdotL);
    vec3 finalCol = mix(waterCol, litFoam, foamMask);

    FragColor = vec4(finalCol, mix(0.93, 0.99, foamMask));
}
