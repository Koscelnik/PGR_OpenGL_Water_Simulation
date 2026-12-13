#include "renderer/OceanRenderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

bool OceanRenderer::init() {
    if (!oceanShader.loadFromFiles("shaders/ocean.vert",
                                   "shaders/ocean.tesc",
                                   "shaders/ocean.tese",
                                   "shaders/ocean.frag")) {
        fprintf(stderr, "Failed to load ocean tessellation shaders\n");
        return false;
    }

    glGetIntegerv(GL_MAX_TESS_GEN_LEVEL, &maxHardwareTessLevel);
    if (maxHardwareTessLevel <= 0) {
        maxHardwareTessLevel = 64;
    }

    oceanMesh.init(8.0f, 7);

    // 1x1 zero fallback texture for local height coupling
    float zeroHeight = 0.0f;
    glGenTextures(1, &localHeightTex);
    glBindTexture(GL_TEXTURE_2D, localHeightTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, 1, 1, 0, GL_RED, GL_FLOAT, &zeroHeight);
    glBindTexture(GL_TEXTURE_2D, 0);
    localTexW = 1;
    localTexH = 1;

    return true;
}

void OceanRenderer::updateLocalHeightTexture(const std::vector<float>& heights, int gridW, int gridH) {
    if (!localHeightTex || gridW <= 0 || gridH <= 0) return;
    if (static_cast<int>(heights.size()) != gridW * gridH) return;

    glBindTexture(GL_TEXTURE_2D, localHeightTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    if (gridW != localTexW || gridH != localTexH) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, gridW, gridH, 0, GL_RED, GL_FLOAT, heights.data());
        localTexW = gridW;
        localTexH = gridH;
    } else {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, gridW, gridH, GL_RED, GL_FLOAT, heights.data());
    }

    glBindTexture(GL_TEXTURE_2D, 0);
}

void OceanRenderer::draw(const OceanParams& params,
                         const glm::mat4& view,
                         const glm::mat4& proj,
                         const glm::vec3& cameraPos,
                         const glm::vec3& lightDir,
                         float time,
                         bool wireframe,
                         const glm::vec2& localCenter,
                         float localHalfW,
                         float localHalfH,
                         const glm::vec4* boatWake,
                         int boatWakeCount,
                         const glm::vec4& boatWakeBounds) {
    const float snapStep = oceanMesh.getBasePatchSize();
    const glm::vec2 gridOrigin(
        std::floor(cameraPos.x / snapStep) * snapStep,
        std::floor(cameraPos.z / snapStep) * snapStep
    );

    const glm::mat4 viewProj = proj * view;
    const float clampedMaxTess = std::min(params.maxTessLevel, static_cast<float>(maxHardwareTessLevel));

    oceanShader.use();

    // TCS uniforms
    oceanShader.setMat4("uViewProj", viewProj);
    oceanShader.setVec3("uCameraPos", cameraPos);
    oceanShader.setVec2("uGridOrigin", gridOrigin);
    oceanShader.setFloat("uBasePatchSize", oceanMesh.getBasePatchSize());
    oceanShader.setInt("uMaxRing", oceanMesh.getRingCount() - 1);
    oceanShader.setFloat("uLodScale", params.lodScale);
    oceanShader.setFloat("uMaxTess", clampedMaxTess);
    oceanShader.setFloat("uFixedTess", std::min(params.fixedTessLevel, static_cast<float>(maxHardwareTessLevel)));
    oceanShader.setFloat("uLodDistExp", params.lodDistanceExponent);
    oceanShader.setInt("uEnableLOD", params.enableAdaptiveLOD ? 1 : 0);
    oceanShader.setInt("uEnableFrustumCull", params.enableFrustumCulling ? 1 : 0);
    oceanShader.setFloat("uMaxWaveHeight", params.maxPossibleHeight);
    oceanShader.setFloat("uMaxHorizDisp", params.maxPossibleHorizDisp);
    oceanShader.setInt("uBlendLocalWater", params.blendLocalWater ? 1 : 0);
    oceanShader.setVec2("uLocalCenter", localCenter);
    oceanShader.setVec2("uLocalHalfSize", glm::vec2(localHalfW, localHalfH));

    // TES uniforms
    oceanShader.setFloat("uTime", time);
    oceanShader.setInt("uWaveCount", params.waveCount);
    oceanShader.setVec4Array("uWaveDirSteepLen", params.waveDirSteepLen, OceanParams::MAX_WAVES);
    oceanShader.setVec4Array("uWaveAmpPhaseSpeed", params.waveAmpPhaseSpeed, OceanParams::MAX_WAVES);
    oceanShader.setFloat("uLocalRippleScale", params.localRippleScale);
    oceanShader.setFloat("uLocalDistortion", params.localDistortion);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, localHeightTex);
    oceanShader.setInt("uLocalHeightTex", 0);

    // Fragment uniforms
    oceanShader.setVec3("uSunDir", glm::normalize(lightDir));
    oceanShader.setVec3("uDeepColor", params.deepColor);
    oceanShader.setVec3("uShallowColor", params.shallowColor);
    oceanShader.setVec3("uSssColor", params.sssColor);
    oceanShader.setVec3("uFoamColor", params.foamColor);
    oceanShader.setFloat("uFoamThreshold", params.foamThreshold);
    oceanShader.setFloat("uFoamIntensity", params.foamIntensity);
    oceanShader.setFloat("uDetailNormalStrength", params.detailNormalStrength);
    oceanShader.setFloat("uFogDistance", params.fogDistance);
    oceanShader.setVec3("uSkyZenithColor", params.skyZenithColor);
    oceanShader.setVec3("uSkyHorizonColor", params.skyHorizonColor);
    oceanShader.setInt("uDebugView", static_cast<int>(params.debugView));
    oceanShader.setInt("uEnableMicroRipples", params.enableMicroRipples ? 1 : 0);
    oceanShader.setFloat("uMicroRippleFreq", params.microRippleFreq);
    oceanShader.setInt("uEnableLocalSharpFoam", params.enableLocalSharpFoam ? 1 : 0);
    oceanShader.setFloat("uLocalFoamThreshold", params.localFoamThreshold);
    oceanShader.setFloat("uLocalFoamIntensity", params.localFoamIntensity);

    oceanShader.setInt("uBoatWakeCount", boatWakeCount);
    oceanShader.setVec4("uBoatWakeBounds", boatWakeBounds);
    if (boatWakeCount > 0 && boatWake != nullptr) {
        oceanShader.setVec4Array("uBoatWake", boatWake, boatWakeCount);
    }

    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    oceanMesh.draw();

    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

void OceanRenderer::destroy() {
    oceanShader.destroy();
    oceanMesh.destroy();
    if (localHeightTex) {
        glDeleteTextures(1, &localHeightTex);
        localHeightTex = 0;
    }
}
