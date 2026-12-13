#pragma once
#include "renderer/Shader.h"
#include "ocean/OceanMesh.h"
#include "ocean/OceanParams.h"
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>

/// Renders the infinite ocean surface using concentric multi-ring patches,
/// OpenGL 4.1 hardware tessellation with crack-free distance LOD, and Gerstner waves.
class OceanRenderer {
public:
    bool init();
    void updateLocalHeightTexture(const std::vector<float>& heights, int gridW, int gridH);
    void draw(const OceanParams& params,
              const glm::mat4& view,
              const glm::mat4& proj,
              const glm::vec3& cameraPos,
              const glm::vec3& lightDir,
              float time,
              bool wireframe,
              const glm::vec2& localCenter,
              float localHalfW,
              float localHalfH,
              const glm::vec4* boatWake = nullptr,
              int boatWakeCount = 0,
              const glm::vec4& boatWakeBounds = glm::vec4(0.0f));
    void destroy();

    int getMaxHardwareTessLevel() const { return maxHardwareTessLevel; }
    const OceanMesh& getMesh() const { return oceanMesh; }

private:
    Shader    oceanShader;
    OceanMesh oceanMesh;

    GLuint localHeightTex = 0;
    int    localTexW = 0;
    int    localTexH = 0;
    GLint  maxHardwareTessLevel = 64;
};
