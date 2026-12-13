#version 410 core

layout(quads, equal_spacing, cw) in;

in vec2  tcsLocalPos[];
in float tcsRingLevel[];
patch in float tcsAvgTess;

uniform mat4      uViewProj;
uniform vec3      uCameraPos;
uniform vec2      uGridOrigin;
uniform float     uTime;
uniform int       uWaveCount;
uniform vec4      uWaveDirSteepLen[16];    // (dir.x, dir.y, Q_i, wavelength)
uniform vec4      uWaveAmpPhaseSpeed[16];  // (amplitude, phaseOffset, omega, 0.0)
uniform int       uBlendLocalWater;
uniform vec2      uLocalCenter;
uniform vec2      uLocalHalfSize;
uniform float     uLocalRippleScale;
uniform float     uLocalDistortion;
uniform sampler2D uLocalHeightTex;

out vec3  vWorldPos;
out vec3  vNormal;
out float vJacobian;
out float vWaveHeight;
out float vRingLevel;
out float vTessLevel;
out float vLocalSharpness;
out float vLocalHeight;

const float PI = 3.14159265359;

void main() {
    float u = gl_TessCoord.x;
    float v = gl_TessCoord.y;

    vec2 p00 = mix(tcsLocalPos[0], tcsLocalPos[1], u);
    vec2 p01 = mix(tcsLocalPos[3], tcsLocalPos[2], u);
    vec2 restXZ = uGridOrigin + mix(p00, p01, v);

    float camDist = length(vec3(restXZ.x, 0.0, restXZ.y) - uCameraPos);

    vec3 disp = vec3(0.0);
    vec3 tangent = vec3(1.0, 0.0, 0.0);
    vec3 bitangent = vec3(0.0, 0.0, 1.0);

    int count = clamp(uWaveCount, 0, 16);
    for (int i = 0; i < count; ++i) {
        vec4 dsl = uWaveDirSteepLen[i];
        vec4 aps = uWaveAmpPhaseSpeed[i];

        vec2  dir    = dsl.xy;
        float Q      = dsl.z;
        float lambda = dsl.w;
        float amp    = aps.x;
        float phase0 = aps.y;
        float omega  = aps.z;

        if (amp <= 1e-5) continue;

        // Smooth distance attenuation to avoid sub-triangle aliasing on far rings
        float atten = 1.0 - smoothstep(lambda * 14.0, lambda * 36.0, camDist);
        if (atten <= 0.001) continue;

        float a = amp * atten;
        float k = (2.0 * PI) / lambda;
        float phase = k * dot(dir, restXZ) - omega * uTime + phase0;

        float c = cos(phase);
        float s = sin(phase);

        disp.x += Q * a * dir.x * c;
        disp.z += Q * a * dir.y * c;
        disp.y += a * s;

        float wa = k * a;
        float qwa = Q * wa;

        tangent   += vec3(-qwa * dir.x * dir.x * s, wa * dir.x * c, -qwa * dir.x * dir.y * s);
        bitangent += vec3(-qwa * dir.x * dir.y * s, wa * dir.y * c, -qwa * dir.y * dir.y * s);
    }

    vec3 worldPos = vec3(restXZ.x, 0.0, restXZ.y) + disp;
    vec3 N = normalize(cross(bitangent, tangent));
    float J = tangent.x * bitangent.z - tangent.z * bitangent.x;
    float localSharp = 0.0;
    float localHOut = 0.0;

    // Hybrid coupling: overlay interactive 2D Wave Equation distortion onto close ocean waves
    if (uBlendLocalWater != 0 && uLocalHalfSize.x > 0.0 && uLocalHalfSize.y > 0.0) {
        vec2 normPos = (worldPos.xz - uLocalCenter + uLocalHalfSize) / (2.0 * uLocalHalfSize);
        vec2 fadeV = smoothstep(vec2(0.0), vec2(0.14), normPos) * smoothstep(vec2(1.0), vec2(0.86), normPos);
        float fade = fadeV.x * fadeV.y;

        if (fade > 0.0001) {
            vec2 texSize = vec2(textureSize(uLocalHeightTex, 0));
            vec2 texel = 1.0 / texSize;
            vec2 uv = (normPos * (texSize - 1.0) + 0.5) * texel;

            float localH = texture(uLocalHeightTex, uv).r;
            localHOut = localH * uLocalRippleScale * fade;
            worldPos.y += localHOut;

            float hL = texture(uLocalHeightTex, uv - vec2(texel.x, 0.0)).r;
            float hR = texture(uLocalHeightTex, uv + vec2(texel.x, 0.0)).r;
            float hD = texture(uLocalHeightTex, uv - vec2(0.0, texel.y)).r;
            float hU = texture(uLocalHeightTex, uv + vec2(0.0, texel.y)).r;

            vec2 worldStep = (2.0 * uLocalHalfSize) / max(texSize - 1.0, vec2(1.0));
            float dHx = ((hR - hL) / max(2.0 * worldStep.x, 0.001)) * uLocalRippleScale * fade;
            float dHz = ((hU - hD) / max(2.0 * worldStep.y, 0.001)) * uLocalRippleScale * fade;

            // Local horizontal wave distortion + slope normal perturbation
            worldPos.xz -= vec2(dHx, dHz) * (uLocalDistortion * 0.18);
            N = normalize(N + vec3(-dHx, 0.0, -dHz));

            // Crest Laplacian & slope sharpness for local disturbance foam
            float lap = (4.0 * localH - (hL + hR + hD + hU)) * uLocalRippleScale * fade;
            float slopeMag = length(vec2(dHx, dHz));
            localSharp = clamp(slopeMag * 0.55 + max(lap, 0.0) * 1.8 + smoothstep(0.08, 0.65, localHOut) * 0.50, 0.0, 2.5);
        }
    }

    vWorldPos       = worldPos;
    vNormal         = N;
    vJacobian       = J;
    vWaveHeight     = disp.y + localHOut;
    vRingLevel      = tcsRingLevel[0];
    vTessLevel      = tcsAvgTess;
    vLocalSharpness = localSharp;
    vLocalHeight    = localHOut;

    gl_Position = uViewProj * vec4(worldPos, 1.0);
}
