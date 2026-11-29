#include "renderer/ObstacleRenderer.h"
#include <cstdio>

bool ObstacleRenderer::init() {
    if (!shader.loadFromFiles("shaders/obstacle.vert", "shaders/obstacle.frag")) {
        fprintf(stderr, "Failed to load obstacle shaders\n");
        return false;
    }

    initCubeMesh();
    return true;
}

void ObstacleRenderer::initCubeMesh() {
    // 24 vertices (pos + normal), 6 faces * 4 vertices = 24
    float vertices[] = {
        // Front (Z+)
        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
        // Back (Z-)
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        // Left (X-)
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        // Right (X+)
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
        // Top (Y+)
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
        // Bottom (Y-)
        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f
    };

    unsigned int indices[] = {
         0,  1,  2,  2,  3,  0, // Front
         4,  5,  6,  6,  7,  4, // Back
         8,  9, 10, 10, 11,  8, // Left
        12, 13, 14, 14, 15, 12, // Right
        16, 17, 18, 18, 19, 16, // Top
        20, 21, 22, 22, 23, 20  // Bottom
    };

    glGenVertexArrays(1, &cubeVao);
    glGenBuffers(1, &cubeVbo);
    glGenBuffers(1, &cubeEbo);

    glBindVertexArray(cubeVao);

    glBindBuffer(GL_ARRAY_BUFFER, cubeVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cubeEbo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // Position attribute (location = 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Normal attribute (location = 1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void ObstacleRenderer::draw(const std::vector<ObstacleBlock>& blocks,
                            int selectedIdx,
                            const glm::mat4& view,
                            const glm::mat4& proj,
                            const glm::vec3& camPos,
                            const glm::vec3& lightDir) {
    if (blocks.empty()) return;

    shader.use();
    shader.setMat4("uView", view);
    shader.setMat4("uProjection", proj);
    shader.setVec3("uCameraPos", camPos);
    shader.setVec3("uLightDir", lightDir);

    glBindVertexArray(cubeVao);

    for (size_t i = 0; i < blocks.size(); ++i) {
        const auto& block = blocks[i];
        if (!block.enabled) continue;

        glm::mat4 model = block.getModelMatrix();
        glm::mat3 normMat = block.getNormalMatrix();

        shader.setMat4("uModel", model);
        shader.setMat3("uNormalMatrix", normMat);
        shader.setVec3("uBlockColor", block.color);
        shader.setFloat("uIsSelected", (static_cast<int>(i) == selectedIdx) ? 1.0f : 0.0f);

        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    }

    glBindVertexArray(0);
}

void ObstacleRenderer::drawBoxes(const std::vector<std::pair<glm::mat4, glm::vec3>>& boxes,
                                 const glm::mat4& view,
                                 const glm::mat4& proj,
                                 const glm::vec3& camPos,
                                 const glm::vec3& lightDir) {
    if (boxes.empty()) return;

    shader.use();
    shader.setMat4("uView", view);
    shader.setMat4("uProjection", proj);
    shader.setVec3("uCameraPos", camPos);
    shader.setVec3("uLightDir", lightDir);

    glBindVertexArray(cubeVao);

    for (const auto& [model, color] : boxes) {
        glm::mat3 normMat = glm::transpose(glm::inverse(glm::mat3(model)));
        shader.setMat4("uModel", model);
        shader.setMat3("uNormalMatrix", normMat);
        shader.setVec3("uBlockColor", color);
        shader.setFloat("uIsSelected", 0.0f);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    }

    glBindVertexArray(0);
}

void ObstacleRenderer::destroy() {
    shader.destroy();
    if (cubeVao) { glDeleteVertexArrays(1, &cubeVao); cubeVao = 0; }
    if (cubeVbo) { glDeleteBuffers(1, &cubeVbo); cubeVbo = 0; }
    if (cubeEbo) { glDeleteBuffers(1, &cubeEbo); cubeEbo = 0; }
}
