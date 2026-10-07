#pragma once
#include "renderer/Shader.h"
#include <glad/gl.h>
#include <glm/glm.hpp>

/// Renders a polished anti-aliased surface cursor on the water plane
class CursorRenderer {
public:
    bool init();
    void draw(const glm::mat4& view, const glm::mat4& proj,
              const glm::vec3& center, float radius, const glm::vec4& color,
              bool isActive = false);
    void destroy();

private:
    Shader shader;
    GLuint quadVao = 0;
    GLuint quadVbo = 0;
};
