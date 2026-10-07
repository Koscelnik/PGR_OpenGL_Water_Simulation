#include "renderer/Renderer.h"
#include "simulation/WaterMesh.h"
#include <glad/gl.h>
#include <algorithm>

bool Renderer::init() {
    if (!waterShader.loadFromFiles("shaders/water.vert", "shaders/water.frag")) {
        return false;
    }
    if (!obstacleRenderer.init()) {
        return false;
    }
    if (!cursorRenderer.init()) {
        return false;
    }
    return true;
}

void Renderer::beginFrame(const Camera& camera, int viewportW, int viewportH) {
    float aspect = static_cast<float>(viewportW) / static_cast<float>(std::max(viewportH, 1));
    viewMatrix = camera.getViewMatrix();
    projMatrix = camera.getProjectionMatrix(aspect);
    cameraPos  = camera.getPosition();

    glViewport(0, 0, viewportW, viewportH);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::renderWater(WaterMesh& mesh) {
    waterShader.use();

    glm::mat4 model(1.0f);
    waterShader.setMat4("uModel", model);
    waterShader.setMat4("uView", viewMatrix);
    waterShader.setMat4("uProjection", projMatrix);
    waterShader.setVec3("uCameraPos", cameraPos);
    waterShader.setVec3("uLightDir", lightDir);
    waterShader.setVec3("uWaterColor", waterColor);
    waterShader.setVec3("uSpecularColor", specularColor);
    waterShader.setFloat("uAmbientStrength", ambientStrength);
    waterShader.setFloat("uSpecularPower", specularPower);
    waterShader.setFloat("uHeightMin", -2.0f);
    waterShader.setFloat("uHeightMax",  2.0f);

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

void Renderer::renderCursor(const glm::vec3& position, float radius, const glm::vec4& color, bool isActive) {
    cursorRenderer.draw(viewMatrix, projMatrix, position, radius, color, isActive);
}

void Renderer::endFrame() {
    // Reserved for post-processing passes
}

void Renderer::destroy() {
    cursorRenderer.destroy();
    obstacleRenderer.destroy();
    waterShader.destroy();
}
