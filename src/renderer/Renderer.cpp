#include "renderer/Renderer.h"
#include "simulation/WaterMesh.h"
#include "simulation/BoatController.h"
#include <glad/gl.h>
#include <algorithm>
#include <utility>

bool Renderer::init() {
    if (!waterShader.loadFromFiles("shaders/water.vert", "shaders/water.frag")) {
        return false;
    }
    if (!waterRipplesShader.loadFromFiles("shaders/water.vert", "shaders/water_ripples.frag")) {
        return false;
    }
    if (!waterFoamShader.loadFromFiles("shaders/water.vert", "shaders/water_foam.frag")) {
        return false;
    }
    if (!waterDetailedFoamShader.loadFromFiles("shaders/water.vert", "shaders/water_detailed_foam.frag")) {
        return false;
    }
    if (!obstacleRenderer.init()) {
        return false;
    }
    if (!cursorRenderer.init()) {
        return false;
    }
    if (!skyRenderer.init()) {
        return false;
    }
    if (!oceanRenderer.init()) {
        return false;
    }
    return true;
}

void Renderer::beginFrame(const Camera& camera, int viewportW, int viewportH) {
    float aspect = static_cast<float>(viewportW) / static_cast<float>(std::max(viewportH, 1));
    viewMatrix = camera.getViewMatrix();
    projMatrix = camera.getProjectionMatrix(aspect);
    cameraPos  = camera.getPosition();

    if (msaaEnabled) {
        glEnable(GL_MULTISAMPLE);
    } else {
        glDisable(GL_MULTISAMPLE);
    }

    glViewport(0, 0, viewportW, viewportH);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::renderSky(const OceanParams& params) {
    skyRenderer.draw(viewMatrix, projMatrix, params.getSunDirection(),
                     params.skyZenithColor, params.skyHorizonColor);
}

void Renderer::renderOcean(const OceanParams& params, float totalTime,
                           const glm::vec2& localCenter, float localHalfW, float localHalfH) {
    oceanRenderer.draw(params, viewMatrix, projMatrix, cameraPos, params.getSunDirection(),
                       totalTime, wireframe, localCenter, localHalfW, localHalfH,
                       boatWakePoints, boatWakeCount, boatWakeBounds);
}

void Renderer::renderWater(WaterMesh& mesh, float totalTime) {
    Shader* activeShader = &waterShader;
    switch (localShaderMode) {
    case LocalWaterShaderMode::Basic:         activeShader = &waterShader; break;
    case LocalWaterShaderMode::MicroRipples:  activeShader = &waterRipplesShader; break;
    case LocalWaterShaderMode::SharpWaveFoam: activeShader = &waterFoamShader; break;
    case LocalWaterShaderMode::Combined:      activeShader = &waterDetailedFoamShader; break;
    }

    activeShader->use();

    glm::mat4 model(1.0f);
    activeShader->setMat4("uModel", model);
    activeShader->setMat4("uView", viewMatrix);
    activeShader->setMat4("uProjection", projMatrix);
    activeShader->setVec3("uCameraPos", cameraPos);
    activeShader->setVec3("uLightDir", lightDir);
    activeShader->setVec3("uWaterColor", waterColor);
    activeShader->setVec3("uSpecularColor", specularColor);
    activeShader->setFloat("uAmbientStrength", ambientStrength);
    activeShader->setFloat("uSpecularPower", specularPower);
    activeShader->setFloat("uHeightMin", -2.0f);
    activeShader->setFloat("uHeightMax",  2.0f);

    if (localShaderMode != LocalWaterShaderMode::Basic) {
        activeShader->setFloat("uTime", totalTime);
        activeShader->setFloat("uRippleStrength", localMicroRippleStrength);
        activeShader->setFloat("uRippleScale", localMicroRippleScale);
        activeShader->setFloat("uFoamThreshold", localFoamThreshold);
        activeShader->setFloat("uFoamIntensity", localFoamIntensity);
        activeShader->setVec3("uFoamColor", localFoamColor);

        if (localShaderMode == LocalWaterShaderMode::SharpWaveFoam ||
            localShaderMode == LocalWaterShaderMode::Combined) {
            activeShader->setInt("uBoatWakeCount", boatWakeCount);
            activeShader->setVec4("uBoatWakeBounds", boatWakeBounds);
            if (boatWakeCount > 0) {
                activeShader->setVec4Array("uBoatWake", boatWakePoints, boatWakeCount);
            }
        }
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    mesh.draw();

    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

void Renderer::renderObstacles(const std::vector<ObstacleBlock>& blocks, int selectedIdx) {
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    obstacleRenderer.draw(blocks, selectedIdx, viewMatrix, projMatrix, cameraPos, lightDir);
}

void Renderer::renderObstaclePreview(const ObstacleBlock& previewBlock) {
    std::vector<ObstacleBlock> single{ previewBlock };
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    obstacleRenderer.draw(single, 0, viewMatrix, projMatrix, cameraPos, lightDir);
}

void Renderer::setBoatWake(const BoatController& boat) {
    boat.getWakeUniformData(boatWakePoints, boatWakeCount, boatWakeBounds);
}

void Renderer::renderBoat(const BoatController& boat) {
    if (!boat.isActive()) return;
    auto parts = boat.getRenderParts();
    if (parts.empty()) return;

    std::vector<std::pair<glm::mat4, glm::vec3>> boxes;
    boxes.reserve(parts.size());
    for (const auto& p : parts) {
        boxes.emplace_back(p.model, p.color);
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    obstacleRenderer.drawBoxes(boxes, viewMatrix, projMatrix, cameraPos, lightDir);
}

void Renderer::renderCursor(const glm::vec3& position, float radius, const glm::vec4& color, bool isActive) {
    cursorRenderer.draw(viewMatrix, projMatrix, position, radius, color, isActive);
}

void Renderer::endFrame() {
    // Reserved for post-processing passes
}

void Renderer::destroy() {
    oceanRenderer.destroy();
    skyRenderer.destroy();
    cursorRenderer.destroy();
    obstacleRenderer.destroy();
    waterDetailedFoamShader.destroy();
    waterFoamShader.destroy();
    waterRipplesShader.destroy();
    waterShader.destroy();
}
