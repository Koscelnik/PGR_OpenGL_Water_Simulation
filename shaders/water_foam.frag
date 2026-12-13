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
        valueNoise(xz * 0.45 + vec2(time * 0.16, -time * 0.11)),
        valueNoise(xz * 0.45 + vec2(-time * 0.13, time * 0.19) + 17.3)
    );
    vec2 p = xz + (warp - 0.5) * 0.85;

    vec2 c1 = voronoiFoam(p * 1.85 + vec2(time * 0.10, -time * 0.07));
    vec2 c2 = voronoiFoam(p * 4.60 + vec2(-time * 0.18, time * 0.14));

    float web1 = 1.0 - smoothstep(0.02, 0.24, c1.y);
    float web2 = 1.0 - smoothstep(0.02, 0.22, c2.y);
    float bubbles = 1.0 - smoothstep(0.18, 0.58, c1.x);

    float micro = valueNoise(p * 9.5 + vec2(time * 0.35, -time * 0.28));
    float macro = valueNoise(p * 0.65 - vec2(time * 0.12, time * 0.09));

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
            float streak = 0.72 + 0.28 * valueNoise(vec2(streakCoord, time * 0.45));

            float surf = clamp((core * 0.95 + vEdge * 0.70) * strength * streak, 0.0, 1.35);
            float aer  = clamp(exp(-r * r * 1.15) * strength * 0.85, 0.0, 1.0);

            maxSurface = max(maxSurface, surf);
            maxAeration = max(maxAeration, aer);
        }
    }

    return vec2(maxSurface, maxAeration);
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

    vec2 boatWake = evaluateBoatWake(vWorldPos.xz, uTime);

    float slope = 1.0 - clamp(N.y, 0.0, 1.0);
    float crestLift = smoothstep(0.04, 0.55, vHeight);

    float sharpness = slope * 2.4 + crestLift * 0.65 + boatWake.x * 1.20;
    float foamBase = smoothstep(uFoamThreshold, uFoamThreshold + 0.50, sharpness);
    float density = clamp(max(foamBase, boatWake.x * 0.92) * uFoamIntensity, 0.0, 1.0);

    float aeration = clamp(max(boatWake.y, density * 0.45), 0.0, 1.0);
    vec3 aerationCol = mix(shallowColor + vec3(0.05, 0.18, 0.18), uFoamColor * 0.72, 0.42);
    waterCol = mix(waterCol, aerationCol, aeration * 0.58);

    float foamMask = computeLacyFoam(vWorldPos.xz, uTime, density);
    vec3 litFoam = uFoamColor * (0.62 + 0.38 * NdotL);
    vec3 finalCol = mix(waterCol, litFoam, foamMask);

    FragColor = vec4(finalCol, mix(0.92, 0.99, max(foamMask, aeration * 0.5)));
}
