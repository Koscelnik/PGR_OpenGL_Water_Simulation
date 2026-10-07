#pragma once
#include "renderer/Shader.h"
#include "simulation/ObstacleBlock.h"
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>

/// Renders 3D oriented obstacle blocks with custom scale, rotation, and position
class ObstacleRenderer {
public:
    bool init();
    void draw(const std::vector<ObstacleBlock>& blocks,
              int selectedIdx,
              const glm::mat4& view,
              const glm::mat4& proj,
              const glm::vec3& camPos,
              const glm::vec3& lightDir);
    void destroy();

private:
    void initCubeMesh();

    Shader shader;
    GLuint cubeVao = 0;
    GLuint cubeVbo = 0;
    GLuint cubeEbo = 0;
};
