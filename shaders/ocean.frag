#version 410 core

in vec3  vWorldPos;
in vec3  vNormal;
in float vJacobian;
in float vWaveHeight;
in float vRingLevel;
in float vTessLevel;
in float vLocalSharpness;
in float vLocalHeight;

uniform vec3  uCameraPos;
uniform vec3  uSunDir;
uniform vec3  uDeepColor;
uniform vec3  uShallowColor;
uniform vec3  uSssColor;
uniform vec3  uFoamColor;
uniform float uFoamThreshold;
uniform float uFoamIntensity;
uniform float uDetailNormalStrength;
uniform float uFogDistance;
uniform vec3  uSkyZenithColor;
uniform vec3  uSkyHorizonColor;
uniform float uTime;
uniform int   uDebugView;
uniform int   uEnableMicroRipples;
uniform float uMicroRippleFreq;
uniform int   uEnableLocalSharpFoam;
uniform float uLocalFoamThreshold;
uniform float uLocalFoamIntensity;

uniform int   uBoatWakeCount;
uniform vec4  uBoatWakeBounds;
uniform vec4  uBoatWake[48]; // (x, z, width, strength)

uniform int   uBlendLocalWater;
uniform vec2  uLocalCenter;
uniform vec2  uLocalHalfSize;

out vec4 FragColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

// Smooth value noise returning (value, d/dx, d/dz)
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

    float val = k0 + k1 * u.x + k2 * u.y + k3 * u.x * u.y;
    float dx = du.x * (k1 + k3 * u.y);
    float dz = du.y * (k2 + k3 * u.x);
    return vec3(val, dx, dz);
}

vec2 hash22(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.xx + p3.yz) * p3.zy);
}

// Cellular Worley noise returning (F1, F2 - F1) for bubbly cavities & lacy webbing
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
    float f1 = sqrt(md1);
    float f2 = sqrt(md2);
    return vec2(f1, f2 - f1);
}

// Multi-layer threshold-eroded cellular & lacy sea foam
float computeLacyFoam(vec2 xz, float time, float density) {
    if (density <= 0.001) return 0.0;

    // Organic swirl warp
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

    // Threshold-eroded dissolution: dense core stays frothy white, edges break into lacy filaments
    float thresh = mix(0.76, 0.10, clamp(density, 0.0, 1.0));
    return smoothstep(thresh, thresh + 0.18, structure);
}

// Evaluates persistent boat wake capsule trail: (surfaceFoamDensity, subsurfaceAeration)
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
            // Turbulent propeller wash core
            float core = exp(-r * r * 3.8);
            // Twin V-wake edge ribbons
            float vEdge = exp(-pow((r - 0.72) / 0.26, 2.0)) * 0.85;

            // Directional streak breakup along wake axis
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

vec2 computeDetailGradient(vec2 xz, float time, float freq) {
    vec2 p = xz * max(freq, 0.1);
    vec2 grad = vec2(0.0);

    // Animated directional capillary wavelets for crisp close-range water detail
    const vec2 dirs[3] = vec2[3](
        vec2( 0.87,  0.49),
        vec2(-0.58,  0.81),
        vec2( 0.34, -0.94)
    );
    const float freqs[3]  = float[3](2.1, 4.3, 7.6);
    const float speeds[3] = float[3](2.0, 3.1, 4.4);
    const float amps[3]   = float[3](0.032, 0.022, 0.014);

    for (int i = 0; i < 3; ++i) {
        float phase = dot(p, dirs[i]) * freqs[i] - time * speeds[i];
        grad += dirs[i] * (cos(phase) * freqs[i] * amps[i]);
    }

    vec3 n1 = valueNoiseGrad(p * 0.42 + vec2(time * 0.55, time * 0.35));
    vec3 n2 = valueNoiseGrad(p * 1.15 + vec2(-time * 0.72, time * 0.52));
    vec3 n3 = valueNoiseGrad(p * 2.85 + vec2(time * 0.90, -time * 0.85));
    grad += n1.yz * 0.45 + n2.yz * 0.32 + n3.yz * 0.16;
    return grad;
}

vec3 computeSkyColor(vec3 dir, vec3 sunDir) {
    float up = clamp(dir.y, 0.0, 1.0);
    float zenithFactor = pow(up, 0.55);
    vec3 sky = mix(uSkyHorizonColor, uSkyZenithColor, zenithFactor);

    float sunDot = max(dot(dir, sunDir), 0.0);
    float horizonGlow = pow(1.0 - up, 4.0) * pow(sunDot, 2.5);
    sky += vec3(0.45, 0.30, 0.16) * horizonGlow;

    sky += vec3(1.0, 0.85, 0.62) * pow(sunDot, 12.0) * 0.35;
    sky += vec3(1.0, 0.96, 0.88) * pow(sunDot, 256.0) * 1.4;
    sky += vec3(2.2, 2.05, 1.75) * smoothstep(0.9993, 0.99985, sunDot);

    if (dir.y < 0.0) {
        sky = mix(uSkyHorizonColor, uSkyHorizonColor * 0.55, clamp(-dir.y * 4.0, 0.0, 1.0));
    }
    return sky;
}

vec3 getLodRingColor(int ring) {
    vec3 palette[7] = vec3[7](
        vec3(0.95, 0.25, 0.25), // Ring 0: Red (finest)
        vec3(0.95, 0.62, 0.18), // Ring 1: Orange
        vec3(0.92, 0.88, 0.20), // Ring 2: Yellow
        vec3(0.25, 0.85, 0.35), // Ring 3: Green
        vec3(0.20, 0.82, 0.88), // Ring 4: Cyan
        vec3(0.28, 0.48, 0.96), // Ring 5: Blue
        vec3(0.75, 0.32, 0.92)  // Ring 6: Purple (outermost)
    );
    return palette[clamp(ring, 0, 6)];
}

vec3 getTessHeatmapColor(float tess) {
    float t = clamp((tess - 1.0) / 63.0, 0.0, 1.0);
    if (t < 0.25) return mix(vec3(0.10, 0.25, 0.85), vec3(0.10, 0.85, 0.90), t / 0.25);
    if (t < 0.50) return mix(vec3(0.10, 0.85, 0.90), vec3(0.20, 0.85, 0.25), (t - 0.25) / 0.25);
    if (t < 0.75) return mix(vec3(0.20, 0.85, 0.25), vec3(0.95, 0.85, 0.15), (t - 0.50) / 0.25);
    return mix(vec3(0.95, 0.85, 0.15), vec3(0.95, 0.18, 0.12), (t - 0.75) / 0.25);
}

void main() {
    vec3 toCam = uCameraPos - vWorldPos;
    float dist = length(toCam);
    vec3 V = toCam / max(dist, 0.0001);
    vec3 L = normalize(uSunDir);

    vec3 geomN = normalize(vNormal);

    // Distance-faded fake small capillary micro-ripples
    vec3 N = geomN;
    if (uEnableMicroRipples != 0) {
        float detailFade = 1.0 - smoothstep(80.0, 650.0, dist);
        vec2 detailGrad = computeDetailGradient(vWorldPos.xz, uTime, uMicroRippleFreq);
        N = normalize(geomN + vec3(-detailGrad.x, 0.0, -detailGrad.y) * (uDetailNormalStrength * detailFade));
    }

    // Debug views
    if (uDebugView == 1) {
        float shade = 0.45 + 0.55 * max(dot(N, L), 0.0);
        vec3 c = getLodRingColor(int(round(vRingLevel))) * shade;
        FragColor = vec4(c, 1.0);
        return;
    }
    if (uDebugView == 2) {
        float shade = 0.55 + 0.45 * max(dot(N, L), 0.0);
        vec3 c = getTessHeatmapColor(vTessLevel) * shade;
        FragColor = vec4(c, 1.0);
        return;
    }
    if (uDebugView == 3) {
        FragColor = vec4(N * 0.5 + 0.5, 1.0);
        return;
    }

    // Schlick Fresnel
    float NdotV = max(dot(N, V), 0.001);
    float fresnel = 0.02 + 0.98 * pow(1.0 - NdotV, 5.0);

    // Sky reflection
    vec3 R = reflect(-V, N);
    R.y = max(R.y, 0.012);
    vec3 skyReflect = computeSkyColor(normalize(R), L);

    // Water body color + wave crest subsurface scattering
    float heightBlend = clamp((vWaveHeight + 1.5) * 0.25, 0.0, 1.0);
    vec3 bodyColor = mix(uDeepColor, uShallowColor, heightBlend);

    float NdotL = max(dot(N, L), 0.0);
    vec3 diffuseLit = bodyColor * (0.30 + 0.70 * NdotL);

    vec3 sssDir = normalize(L + N * 0.45);
    float sssDot = pow(max(dot(V, -sssDir), 0.0), 4.0);
    float crestMask = smoothstep(-0.2, 2.2, vWaveHeight);
    vec3 sss = uSssColor * sssDot * crestMask * 0.75;

    // Dual-lobe sun specular
    vec3 H = normalize(L + V);
    float NdotH = max(dot(N, H), 0.0);
    float specTight = pow(NdotH, 380.0) * 2.2;
    float specBroad = pow(NdotH, 48.0) * 0.16;
    vec3 sunSpec = vec3(1.0, 0.95, 0.85) * (specTight + specBroad);

    // Evaluate persistent boat wake & local sharp-wave signals
    vec2 boatWake = (uEnableLocalSharpFoam != 0) ? evaluateBoatWake(vWorldPos.xz, uTime) : vec2(0.0);

    // Jacobian-based global whitecap foam + local wave/wake foam
    float foamBase = smoothstep(uFoamThreshold + 0.25, uFoamThreshold - 0.30, vJacobian);
    float globalDensity = clamp(foamBase * uFoamIntensity, 0.0, 1.2);

    float localDensity = 0.0;
    if (uEnableLocalSharpFoam != 0) {
        float localSignal = vLocalSharpness + boatWake.x * 1.25;
        float localFoamBase = smoothstep(uLocalFoamThreshold, uLocalFoamThreshold + 0.55, localSignal);
        localDensity = clamp(max(localFoamBase, boatWake.x * 0.92) * uLocalFoamIntensity, 0.0, 1.2);
    }

    // Subsurface turquoise-white aeration under churning wakes and breaking crests
    float aeration = clamp(max(boatWake.y, localDensity * 0.48), 0.0, 1.0);
    vec3 aerationColor = mix(uShallowColor * 1.35 + vec3(0.05, 0.18, 0.18), uFoamColor * 0.72, 0.42);
    vec3 waterBody = mix(diffuseLit + sss, aerationColor, aeration * 0.65);

    vec3 waterCol = mix(waterBody, skyReflect, clamp(fresnel * 0.92 * (1.0 - aeration * 0.45), 0.0, 1.0)) + sunSpec;

    float combinedDensity = clamp(max(globalDensity, localDensity), 0.0, 1.0);
    float foamMask = computeLacyFoam(vWorldPos.xz, uTime, combinedDensity);
    foamMask = clamp(foamMask * mix(0.85, 1.0, max(uFoamIntensity, uLocalFoamIntensity)), 0.0, 1.0);

    // Suppress mirror specular where thick cellular foam covers the surface
    waterCol *= (1.0 - foamMask * 0.15);
    vec3 litFoam = uFoamColor * (0.62 + 0.38 * NdotL);
    waterCol = mix(waterCol, litFoam, foamMask);

    // Atmospheric horizon fog melting seamlessly into sky before mesh boundary (4096 m)
    float expFog = 1.0 - exp(-pow(dist / max(uFogDistance, 100.0), 1.55));
    float boundaryFog = smoothstep(2600.0, 3850.0, dist);
    float fogFactor = clamp(max(expFog, boundaryFog), 0.0, 1.0);

    vec3 viewRay = normalize(vWorldPos - uCameraPos);
    vec3 horizonColor = computeSkyColor(vec3(viewRay.x, max(viewRay.y, 0.002), viewRay.z), L);
    vec3 finalColor = mix(waterCol, horizonColor, fogFactor);

    // Simulation Borders debug overlay (uDebugView == 4)
    if (uDebugView == 4) {
        if (uLocalHalfSize.x > 0.0 && uLocalHalfSize.y > 0.0) {
            vec2 rel = abs(vWorldPos.xz - uLocalCenter);
            vec2 normPos = (vWorldPos.xz - uLocalCenter + uLocalHalfSize) / (2.0 * uLocalHalfSize);
            bool insideZone = (normPos.x >= 0.0 && normPos.x <= 1.0 && normPos.y >= 0.0 && normPos.y <= 1.0);

            if (insideZone) {
                vec3 zoneTint = (uBlendLocalWater != 0) ? vec3(0.05, 0.75, 0.95) : vec3(0.55, 0.55, 0.65);
                finalColor = mix(finalColor, zoneTint, 0.14);
            }

            // Outer local simulation boundary (red-orange)
            float edgeDist = max(rel.x - uLocalHalfSize.x, rel.y - uLocalHalfSize.y);
            float outerLine = 1.0 - smoothstep(0.0, 0.45, abs(edgeDist));
            finalColor = mix(finalColor, vec3(1.0, 0.28, 0.12), outerLine * 0.95);

            // Inner fade / sponge margin boundary at 0.14 / 0.86 (amber dashed)
            vec2 innerHalf = uLocalHalfSize * 0.72;
            float innerDist = max(rel.x - innerHalf.x, rel.y - innerHalf.y);
            float dash = step(0.45, fract((vWorldPos.x + vWorldPos.z) * 0.35));
            float innerLine = (1.0 - smoothstep(0.0, 0.32, abs(innerDist))) * dash;
            finalColor = mix(finalColor, vec3(1.0, 0.80, 0.18), innerLine * 0.85);

            // Local zone center crosshair (bright green)
            float crossH = (1.0 - smoothstep(0.0, 0.25, rel.x)) * (1.0 - smoothstep(2.0, 2.6, rel.y));
            float crossV = (1.0 - smoothstep(0.0, 0.25, rel.y)) * (1.0 - smoothstep(2.0, 2.6, rel.x));
            float crossMask = max(crossH, crossV);
            finalColor = mix(finalColor, vec3(0.20, 1.0, 0.35), crossMask * 0.95);
        }

        // Boat wake bounds box (magenta dashed)
        if (uBoatWakeCount >= 2) {
            vec2 bCenter = 0.5 * (uBoatWakeBounds.xy + uBoatWakeBounds.zw);
            vec2 bHalf   = 0.5 * (uBoatWakeBounds.zw - uBoatWakeBounds.xy);
            vec2 bRel    = abs(vWorldPos.xz - bCenter);
            float bDist  = max(bRel.x - bHalf.x, bRel.y - bHalf.y);
            float bDash  = step(0.5, fract((vWorldPos.x - vWorldPos.z) * 0.4));
            float bLine  = (1.0 - smoothstep(0.0, 0.35, abs(bDist))) * bDash;
            finalColor = mix(finalColor, vec3(1.0, 0.25, 0.85), bLine * 0.90);
        }
    }

    FragColor = vec4(finalColor, 1.0);
}
