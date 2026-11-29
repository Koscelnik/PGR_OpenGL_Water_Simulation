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

    vec3 waterCol = mix(diffuseLit + sss, skyReflect, clamp(fresnel * 0.92, 0.0, 1.0)) + sunSpec;

    // Jacobian-based global whitecap foam + local sharp-wave disturbance foam
    float foamBase = smoothstep(uFoamThreshold + 0.25, uFoamThreshold - 0.30, vJacobian);
    float foamNoise1 = valueNoiseGrad(vWorldPos.xz * 0.35 + vec2(uTime * 0.25, -uTime * 0.18)).x;
    float foamNoise2 = valueNoiseGrad(vWorldPos.xz * 1.40 - vec2(uTime * 0.45, uTime * 0.32)).x;
    float foamNoise3 = valueNoiseGrad(vWorldPos.xz * 4.20 + vec2(uTime * 0.65, -uTime * 0.55)).x;
    float foamPattern = smoothstep(0.26, 0.78, foamNoise1 * 0.52 + foamNoise2 * 0.32 + foamNoise3 * 0.16);
    float globalFoamMask = clamp(foamBase * foamPattern * uFoamIntensity, 0.0, 1.0);

    float localFoamMask = 0.0;
    if (uEnableLocalSharpFoam != 0) {
        vec3 dNdx = dFdx(geomN);
        vec3 dNdy = dFdy(geomN);
        vec3 dPdx = dFdx(vWorldPos);
        vec3 dPdy = dFdy(vWorldPos);
        float worldCurv = length(dNdx) / max(length(dPdx), 0.004)
                        + length(dNdy) / max(length(dPdy), 0.004);
        float localActive = smoothstep(0.05, 0.25, vLocalSharpness);
        float localSignal = vLocalSharpness + worldCurv * 0.22 * localActive;
        float localFoamBase = smoothstep(uLocalFoamThreshold, uLocalFoamThreshold + 0.55, localSignal);
        localFoamMask = clamp(localFoamBase * foamPattern * uLocalFoamIntensity, 0.0, 1.0);
    }

    float foamMask = clamp(max(globalFoamMask, localFoamMask), 0.0, 1.0);
    vec3 litFoam = uFoamColor * (0.55 + 0.45 * NdotL);
    waterCol = mix(waterCol, litFoam, foamMask);

    // Atmospheric horizon fog melting seamlessly into sky before mesh boundary (4096 m)
    float expFog = 1.0 - exp(-pow(dist / max(uFogDistance, 100.0), 1.55));
    float boundaryFog = smoothstep(2600.0, 3850.0, dist);
    float fogFactor = clamp(max(expFog, boundaryFog), 0.0, 1.0);

    vec3 viewRay = normalize(vWorldPos - uCameraPos);
    vec3 horizonColor = computeSkyColor(vec3(viewRay.x, max(viewRay.y, 0.002), viewRay.z), L);
    vec3 finalColor = mix(waterCol, horizonColor, fogFactor);

    FragColor = vec4(finalColor, 1.0);
}
