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

uniform int   uBoatWakeCount;
uniform vec4  uBoatWakeBounds;
uniform vec4  uBoatWake[48];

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

vec2 hash22(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.xx + p3.yz) * p3.zy);
}

vec2 voronoiFoam(vec2 p) {
    vec2 n = floor(p);
    vec2 f = fract(p);
    float md1 = 8.0;
    float md2 = 8.0;
    for (int j = -1; j <= 1; ++j) {
        for (int i = -1; i <= 1; ++i) {
            vec2 g = vec2(float(i), float(j));
            vec2 o = hash22(n + g);
            vec2 r = g + o - f;
            float d = dot(r, r);
            if (d < md1) {
                md2 = md1;
                md1 = d;
            } else if (d < md2) {
                md2 = d;
            }
        }
    }
    return vec2(sqrt(md1), sqrt(md2) - sqrt(md1));
}

float computeLacyFoam(vec2 xz, float time, float density) {
    if (density <= 0.001) return 0.0;

    vec2 warp = vec2(
        valueNoiseGrad(xz * 0.45 + vec2(time * 0.16, -time * 0.11)).x,
        valueNoiseGrad(xz * 0.45 + vec2(-time * 0.13, time * 0.19) + 17.3).x
    );
    vec2 p = xz + (warp - 0.5) * 0.85;

    vec2 c1 = voronoiFoam(p * 1.85 + vec2(time * 0.10, -time * 0.07));
    vec2 c2 = voronoiFoam(p * 4.60 + vec2(-time * 0.18, time * 0.14));

    float web1 = 1.0 - smoothstep(0.02, 0.24, c1.y);
    float web2 = 1.0 - smoothstep(0.02, 0.22, c2.y);
    float bubbles = 1.0 - smoothstep(0.18, 0.58, c1.x);

    float micro = valueNoiseGrad(p * 9.5 + vec2(time * 0.35, -time * 0.28)).x;
    float macro = valueNoiseGrad(p * 0.65 - vec2(time * 0.12, time * 0.09)).x;

    float structure = web1 * 0.44 + web2 * 0.28 + bubbles * 0.14 + micro * 0.14;
    structure *= mix(0.65, 1.25, macro);

    float thresh = mix(0.76, 0.10, clamp(density, 0.0, 1.0));
    return smoothstep(thresh, thresh + 0.18, structure);
}

vec2 evaluateBoatWake(vec2 xz, float time) {
    if (uBoatWakeCount < 2) return vec2(0.0);
    if (xz.x < uBoatWakeBounds.x || xz.y < uBoatWakeBounds.y ||
        xz.x > uBoatWakeBounds.z || xz.y > uBoatWakeBounds.w) {
        return vec2(0.0);
    }

    float maxSurface = 0.0;
    float maxAeration = 0.0;

    for (int i = 0; i < uBoatWakeCount - 1; ++i) {
        vec4 p0 = uBoatWake[i];
        vec4 p1 = uBoatWake[i + 1];

        vec2 ab = p1.xy - p0.xy;
        float abLenSq = dot(ab, ab);
        float t = (abLenSq > 1e-5) ? clamp(dot(xz - p0.xy, ab) / abLenSq, 0.0, 1.0) : 0.0;
        vec2 closest = p0.xy + ab * t;

        float width = mix(p0.z, p1.z, t);
        float strength = mix(p0.w, p1.w, t);
        float dist = length(xz - closest);
        float r = dist / max(width, 0.1);

        if (r < 1.85) {
            float core = exp(-r * r * 3.8);
            float vEdge = exp(-pow((r - 0.72) / 0.26, 2.0)) * 0.85;

            vec2 dir = (abLenSq > 1e-5) ? (ab / sqrt(abLenSq)) : vec2(0.0, 1.0);
            vec2 perp = vec2(-dir.y, dir.x);
            float streakCoord = dot(xz, dir) * 0.55 + dot(xz, perp) * 2.4;
            float streak = 0.72 + 0.28 * valueNoiseGrad(vec2(streakCoord, time * 0.45)).x;

            float surf = clamp((core * 0.95 + vEdge * 0.70) * strength * streak, 0.0, 1.35);
            float aer  = clamp(exp(-r * r * 1.15) * strength * 0.85, 0.0, 1.0);

            maxSurface = max(maxSurface, surf);
            maxAeration = max(maxAeration, aer);
        }
    }

    return vec2(maxSurface, maxAeration);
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

    // 2. Sharp-wave white foam + persistent boat wake + subsurface aeration
    vec2 boatWake = evaluateBoatWake(vWorldPos.xz, uTime);

    float slope = 1.0 - clamp(geomN.y, 0.0, 1.0);
    float crestLift = smoothstep(0.04, 0.55, vHeight);

    float sharpness = slope * 2.4 + crestLift * 0.65 + boatWake.x * 1.20;
    float foamBase = smoothstep(uFoamThreshold, uFoamThreshold + 0.50, sharpness);
    float density = clamp(max(foamBase, boatWake.x * 0.92) * uFoamIntensity, 0.0, 1.0);

    float aeration = clamp(max(boatWake.y, density * 0.45), 0.0, 1.0);
    vec3 aerationCol = mix(shallowColor + vec3(0.05, 0.18, 0.18), uFoamColor * 0.72, 0.42);
    waterCol = mix(waterCol, aerationCol, aeration * 0.58);

    float foamMask = computeLacyFoam(vWorldPos.xz, uTime, density);
    waterCol *= (1.0 - foamMask * 0.15);
    vec3 litFoam = uFoamColor * (0.62 + 0.38 * NdotL);
    vec3 finalCol = mix(waterCol, litFoam, foamMask);

    FragColor = vec4(finalCol, mix(0.93, 0.99, max(foamMask, aeration * 0.5)));
}
