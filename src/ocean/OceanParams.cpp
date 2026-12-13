#include "ocean/OceanParams.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace {
constexpr float PI = 3.14159265358979323846f;
constexpr float GRAVITY = 9.81f;
} // namespace

void OceanParams::regenerateWaves() {
    waveCount = std::clamp(waveCount, 1, MAX_WAVES);
    waveHeight = std::max(waveHeight, 0.0f);
    steepness = std::clamp(steepness, 0.0f, 0.85f);
    minWavelength = std::max(minWavelength, 1.0f);
    maxWavelength = std::max(maxWavelength, minWavelength + 0.5f);

    std::mt19937 rng(static_cast<unsigned int>(seed));
    std::uniform_real_distribution<float> uni01(0.0f, 1.0f);
    std::uniform_real_distribution<float> uniPhase(0.0f, 2.0f * PI);

    const float baseWindRad = glm::radians(windDirectionDeg);
    const float spreadRad = glm::radians(windSpreadDeg);

    float wavelengths[MAX_WAVES]{};
    float rawAmps[MAX_WAVES]{};
    float rawAmpSum = 0.0f;

    const float logMin = std::log(minWavelength);
    const float logMax = std::log(maxWavelength);

    for (int i = 0; i < waveCount; ++i) {
        float t = (waveCount > 1)
                      ? static_cast<float>(i) / static_cast<float>(waveCount - 1)
                      : 0.0f;
        // Logarithmic distribution from long swells (i=0) to short wind chop
        float jitter = (uni01(rng) - 0.5f) * (0.65f / static_cast<float>(waveCount));
        float u = std::clamp(t + jitter, 0.0f, 1.0f);
        float lambda = std::exp(logMax + u * (logMin - logMax));
        wavelengths[i] = lambda;

        // Longer swells carry larger amplitude
        float amp = std::pow(lambda / maxWavelength, 0.78f) * (0.85f + 0.30f * uni01(rng));
        rawAmps[i] = amp;
        rawAmpSum += amp;
    }

    // Scale amplitudes so waveHeight corresponds naturally to overall sea height
    const float targetAmpSum = waveHeight * 2.2f;
    const float ampScale = (rawAmpSum > 1e-6f) ? (targetAmpSum / rawAmpSum) : 0.0f;

    float kArr[MAX_WAVES]{};
    float ampArr[MAX_WAVES]{};
    float qArr[MAX_WAVES]{};
    float totalSteepnessSum = 0.0f;

    for (int i = 0; i < waveCount; ++i) {
        float lambda = wavelengths[i];
        float k = (2.0f * PI) / lambda;
        float omega = std::sqrt(GRAVITY * k);
        float amp = rawAmps[i] * ampScale;

        // Wind direction + spread; add slight cross-swell angle for first few swells
        float angleOffset = (uni01(rng) * 2.0f - 1.0f) * spreadRad;
        if (i > 0 && i < 3) {
            angleOffset += ((i % 2 == 0) ? 1.0f : -1.0f) * spreadRad * 0.35f;
        }
        float dirRad = baseWindRad + angleOffset;
        glm::vec2 dir(std::cos(dirRad), std::sin(dirRad));

        // Initial per-wave steepness Q_i, weighted slightly toward medium-long waves
        float ka = k * amp;
        float q = 0.0f;
        if (ka > 1e-5f && steepness > 0.0f) {
            float weight = 0.75f + 0.5f * (1.0f - static_cast<float>(i) / static_cast<float>(std::max(waveCount - 1, 1)));
            q = (steepness * weight) / (static_cast<float>(waveCount) * ka);
            // Clamp single-wave contribution k*Q*A <= 0.35 to prevent localized looping
            float maxSingleQ = 0.35f / ka;
            q = std::min(q, maxSingleQ);
        }

        kArr[i] = k;
        ampArr[i] = amp;
        qArr[i] = q;
        totalSteepnessSum += ka * q;

        waveDirSteepLen[i] = glm::vec4(dir.x, dir.y, q, lambda);
        waveAmpPhaseSpeed[i] = glm::vec4(amp, uniPhase(rng), omega, 0.0f);
    }

    // Global Gerstner self-intersection guard: sum(k_i * Q_i * A_i) <= steepness
    if (totalSteepnessSum > steepness && totalSteepnessSum > 1e-6f) {
        float scaleQ = steepness / totalSteepnessSum;
        for (int i = 0; i < waveCount; ++i) {
            qArr[i] *= scaleQ;
            waveDirSteepLen[i].z = qArr[i];
        }
    }

    for (int i = waveCount; i < MAX_WAVES; ++i) {
        waveDirSteepLen[i] = glm::vec4(1.0f, 0.0f, 0.0f, 10.0f);
        waveAmpPhaseSpeed[i] = glm::vec4(0.0f);
    }

    // Conservative bounds for frustum culling AABB padding
    float ampTotal = 0.0f;
    float horizTotal = 0.0f;
    for (int i = 0; i < waveCount; ++i) {
        ampTotal += ampArr[i];
        horizTotal += qArr[i] * ampArr[i];
    }
    maxPossibleHeight = ampTotal + 1.5f;
    maxPossibleHorizDisp = horizTotal + 1.5f;
}

void OceanParams::applyPreset(OceanPreset preset) {
    activePreset = preset;
    switch (preset) {
    case OceanPreset::Calm:
        waveCount = 14;
        waveHeight = 0.55f;
        steepness = 0.40f;
        minWavelength = 6.0f;
        maxWavelength = 110.0f;
        windSpreadDeg = 35.0f;
        foamThreshold = 0.50f;
        foamIntensity = 0.25f;
        detailNormalStrength = 0.22f;
        fogDistance = 2100.0f;
        sunElevationDeg = 32.0f;
        sunAzimuthDeg = 40.0f;
        deepColor = glm::vec3(0.015f, 0.11f, 0.20f);
        shallowColor = glm::vec3(0.04f, 0.34f, 0.40f);
        sssColor = glm::vec3(0.08f, 0.60f, 0.52f);
        skyZenithColor = glm::vec3(0.15f, 0.38f, 0.74f);
        skyHorizonColor = glm::vec3(0.72f, 0.84f, 0.94f);
        break;

    case OceanPreset::Moderate:
        waveCount = 16;
        waveHeight = 1.65f;
        steepness = 0.70f;
        minWavelength = 7.0f;
        maxWavelength = 160.0f;
        windSpreadDeg = 42.0f;
        foamThreshold = 0.64f;
        foamIntensity = 1.08f;
        detailNormalStrength = 0.28f;
        fogDistance = 1900.0f;
        sunElevationDeg = 22.0f;
        sunAzimuthDeg = 40.0f;
        deepColor = glm::vec3(0.012f, 0.085f, 0.165f);
        shallowColor = glm::vec3(0.03f, 0.28f, 0.34f);
        sssColor = glm::vec3(0.06f, 0.55f, 0.48f);
        skyZenithColor = glm::vec3(0.14f, 0.34f, 0.66f);
        skyHorizonColor = glm::vec3(0.68f, 0.80f, 0.90f);
        break;

    case OceanPreset::Rough:
        waveCount = 16;
        waveHeight = 3.10f;
        steepness = 0.80f;
        minWavelength = 9.0f;
        maxWavelength = 210.0f;
        windSpreadDeg = 48.0f;
        foamThreshold = 0.46f;
        foamIntensity = 1.15f;
        detailNormalStrength = 0.34f;
        fogDistance = 1650.0f;
        sunElevationDeg = 16.0f;
        sunAzimuthDeg = 55.0f;
        deepColor = glm::vec3(0.010f, 0.068f, 0.125f);
        shallowColor = glm::vec3(0.025f, 0.22f, 0.27f);
        sssColor = glm::vec3(0.05f, 0.46f, 0.42f);
        skyZenithColor = glm::vec3(0.14f, 0.26f, 0.45f);
        skyHorizonColor = glm::vec3(0.56f, 0.66f, 0.74f);
        break;

    case OceanPreset::Storm:
        waveCount = 16;
        waveHeight = 5.00f;
        steepness = 0.84f;
        minWavelength = 12.0f;
        maxWavelength = 260.0f;
        windSpreadDeg = 52.0f;
        foamThreshold = 0.52f;
        foamIntensity = 1.45f;
        detailNormalStrength = 0.40f;
        fogDistance = 1350.0f;
        sunElevationDeg = 10.0f;
        sunAzimuthDeg = 65.0f;
        deepColor = glm::vec3(0.008f, 0.045f, 0.085f);
        shallowColor = glm::vec3(0.02f, 0.16f, 0.20f);
        sssColor = glm::vec3(0.04f, 0.36f, 0.34f);
        skyZenithColor = glm::vec3(0.09f, 0.14f, 0.22f);
        skyHorizonColor = glm::vec3(0.36f, 0.42f, 0.48f);
        break;
    }

    regenerateWaves();
}

glm::vec3 OceanParams::getSunDirection() const {
    float elev = glm::radians(std::clamp(sunElevationDeg, 1.0f, 89.0f));
    float azim = glm::radians(sunAzimuthDeg);
    return glm::normalize(glm::vec3(
        std::cos(elev) * std::cos(azim),
        std::sin(elev),
        std::cos(elev) * std::sin(azim)
    ));
}

glm::vec3 OceanParams::evaluateWaveSurface(float worldX, float worldZ, float time, const glm::vec3& cameraPos) const {
    float camDist = glm::length(glm::vec3(worldX, 0.0f, worldZ) - cameraPos);

    auto smoothstepf = [](float edge0, float edge1, float x) {
        float t = std::clamp((x - edge0) / std::max(edge1 - edge0, 1e-5f), 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    };

    int count = std::clamp(waveCount, 0, MAX_WAVES);
    auto evalAtRest = [&](float rx, float rz) -> glm::vec3 {
        glm::vec2 rXZ(rx, rz);
        glm::vec3 disp(0.0f);
        for (int i = 0; i < count; ++i) {
            const glm::vec4& dsl = waveDirSteepLen[i];
            const glm::vec4& aps = waveAmpPhaseSpeed[i];

            float lambda = dsl.w;
            float amp = aps.x;
            if (amp <= 1e-5f) continue;

            float atten = 1.0f - smoothstepf(lambda * 14.0f, lambda * 36.0f, camDist);
            if (atten <= 0.001f) continue;

            float a = amp * atten;
            float k = (2.0f * PI) / lambda;
            glm::vec2 dir(dsl.x, dsl.y);
            float phase = k * glm::dot(dir, rXZ) - aps.z * time + aps.y;

            float c = std::cos(phase);
            float s = std::sin(phase);
            disp.x += dsl.z * a * dir.x * c;
            disp.z += dsl.z * a * dir.y * c;
            disp.y += a * s;
        }
        return glm::vec3(rx + disp.x, disp.y, rz + disp.z);
    };

    // Fixed-point inversion to find the rest XZ whose Gerstner displacement lands at (worldX, worldZ)
    glm::vec2 restXZ(worldX, worldZ);
    for (int iter = 0; iter < 3; ++iter) {
        glm::vec3 s = evalAtRest(restXZ.x, restXZ.y);
        restXZ.x -= (s.x - worldX);
        restXZ.y -= (s.z - worldZ);
    }

    return evalAtRest(restXZ.x, restXZ.y);
}
