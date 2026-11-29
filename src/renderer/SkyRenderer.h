#pragma once
#include "renderer/Shader.h"
#include <glad/gl.h>
#include <glm/glm.hpp>

/// Renders a procedural atmospheric sky dome as a fullscreen triangle behind the scene.
class SkyRenderer {
public:
    bool init();
    void draw(const glm::mat4& view,
              const glm::mat4& proj,
              const glm::vec3& sunDir,
              const glm::vec3& zenithColor,
              const glm::vec3& horizonColor);
    void destroy();

private:
    Shader shader;
    GLuint vao = 0;
};
