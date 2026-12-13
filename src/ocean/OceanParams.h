#pragma once
#include <glm/glm.hpp>

enum class WaterSceneMode {
    LocalPool     = 0,
    InfiniteOcean = 1,
    HybridOcean   = 2
};

enum class LocalWaterShaderMode {
    Basic         = 0,
    MicroRipples  = 1,
    SharpWaveFoam = 2,
    Combined      = 3
};

enum class OceanDebugView {
    Shaded      = 0,
    LodRings    = 1,
    TessHeatmap = 2,
    Normals     = 3,
    SimBorders  = 4
};

enum class OceanPreset {
    Calm     = 0,
    Moderate = 1,
    Rough    = 2,
    Storm    = 3
};

/// Configuration and precomputed Gerstner wave spectrum for the infinite ocean.
struct OceanParams {
    static constexpr int MAX_WAVES = 16;

    // ── Wave Spectrum Inputs ───────────────────────────────────
    int   waveCount        = 16;
    float waveHeight       = 1.65f;
    float steepness        = 0.70f;
    float windDirectionDeg = 35.0f;
    float windSpreadDeg    = 42.0f;
    float minWavelength    = 7.0f;
    float maxWavelength    = 160.0f;
    float timeScale        = 1.0f;
    int   seed             = 1337;
    bool  paused           = false;

    // ── GPU Tessellation & Distance LOD ────────────────────────
    bool  enableAdaptiveLOD    = true;
    bool  enableFrustumCulling = true;
    float lodScale             = 44.0f;
    float maxTessLevel         = 64.0f;
    float fixedTessLevel       = 8.0f;
    float lodDistanceExponent  = 0.20f;

    // ── Shading & Atmosphere ───────────────────────────────────
    glm::vec3 deepColor            = glm::vec3(0.012f, 0.085f, 0.165f);
    glm::vec3 shallowColor         = glm::vec3(0.03f, 0.28f, 0.34f);
    glm::vec3 sssColor             = glm::vec3(0.06f, 0.55f, 0.48f);
    glm::vec3 foamColor            = glm::vec3(0.92f, 0.96f, 1.0f);
    float     foamThreshold        = 0.64f;
    float     foamIntensity        = 1.08f;
    float     detailNormalStrength = 0.28f;
    float     fogDistance          = 1900.0f;
    float     sunElevationDeg      = 22.0f;
    float     sunAzimuthDeg        = 40.0f;
    glm::vec3 skyZenithColor       = glm::vec3(0.14f, 0.34f, 0.66f);
    glm::vec3 skyHorizonColor      = glm::vec3(0.68f, 0.80f, 0.90f);

    // ── Debug & Hybrid Coupling ────────────────────────────────
    OceanDebugView debugView          = OceanDebugView::Shaded;
    bool           blendLocalWater    = false;
    float          localRippleScale   = 1.65f;
    float          localDistortion    = 0.85f;
    bool           enableMicroRipples = true;
    float          microRippleFreq    = 1.0f;
    bool           enableLocalSharpFoam = true;
    float          localFoamThreshold = 0.55f;
    float          localFoamIntensity = 0.61f;
    OceanPreset    activePreset       = OceanPreset::Moderate;

    // ── Precomputed GPU Wave Uniforms ──────────────────────────
    // (dir.x, dir.y, Q_i, wavelength)
    glm::vec4 waveDirSteepLen[MAX_WAVES]{};
    // (amplitude, phaseOffset, omega, 0.0)
    glm::vec4 waveAmpPhaseSpeed[MAX_WAVES]{};

    float maxPossibleHeight    = 4.0f;
    float maxPossibleHorizDisp = 4.0f;

    void regenerateWaves();
    void applyPreset(OceanPreset preset);
    glm::vec3 getSunDirection() const;
    glm::vec3 evaluateWaveSurface(float worldX, float worldZ, float time, const glm::vec3& cameraPos) const;
};
