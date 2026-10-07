#include "renderer/CursorRenderer.h"
#include <cstdio>

bool CursorRenderer::init() {
    if (!shader.loadFromFiles("shaders/cursor.vert", "shaders/cursor.frag")) {
        fprintf(stderr, "Failed to load cursor shaders\n");
        return false;
    }

    // Horizontal quad on XZ plane: [-1, 0, -1] to [1, 0, 1]
    float vertices[] = {
        -1.0f, 0.0f, -1.0f,
         1.0f, 0.0f, -1.0f,
         1.0f, 0.0f,  1.0f,

        -1.0f, 0.0f, -1.0f,
         1.0f, 0.0f,  1.0f,
        -1.0f, 0.0f,  1.0f
    };

    glGenVertexArrays(1, &quadVao);
    glGenBuffers(1, &quadVbo);

    glBindVertexArray(quadVao);
    glBindBuffer(GL_ARRAY_BUFFER, quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    return true;
}

void CursorRenderer::draw(const glm::mat4& view, const glm::mat4& proj,
                          const glm::vec3& center, float radius, const glm::vec4& color,
                          bool isActive) {
    if (radius <= 0.0f) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    shader.use();
    shader.setMat4("uView", view);
    shader.setMat4("uProjection", proj);
    shader.setVec3("uCenter", center);
    shader.setFloat("uRadius", radius);
    shader.setFloat("uIsActive", isActive ? 1.0f : 0.0f);
    glUniform4fv(glGetUniformLocation(shader.getProgram(), "uColor"), 1, &color.r);

    glBindVertexArray(quadVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void CursorRenderer::destroy() {
    shader.destroy();
    if (quadVao) { glDeleteVertexArrays(1, &quadVao); quadVao = 0; }
    if (quadVbo) { glDeleteBuffers(1, &quadVbo); quadVbo = 0; }
}
