#include "renderer/SkyRenderer.h"
#include <glm/gtc/matrix_inverse.hpp>
#include <cstdio>

bool SkyRenderer::init() {
    if (!shader.loadFromFiles("shaders/sky.vert", "shaders/sky.frag")) {
        fprintf(stderr, "Failed to load sky shaders\n");
        return false;
    }

    glGenVertexArrays(1, &vao);
    return true;
}

void SkyRenderer::draw(const glm::mat4& view,
                       const glm::mat4& proj,
                       const glm::vec3& sunDir,
                       const glm::vec3& zenithColor,
                       const glm::vec3& horizonColor) {
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    shader.use();
    shader.setMat4("uInvProjection", glm::inverse(proj));
    shader.setMat4("uInvView", glm::inverse(view));
    shader.setVec3("uSunDir", glm::normalize(sunDir));
    shader.setVec3("uSkyZenithColor", zenithColor);
    shader.setVec3("uSkyHorizonColor", horizonColor);

    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void SkyRenderer::destroy() {
    shader.destroy();
    if (vao) {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
}
