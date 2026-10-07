#pragma once
#include "renderer/Shader.h"
#include "renderer/Camera.h"
#include "renderer/ObstacleRenderer.h"
#include "renderer/CursorRenderer.h"
#include "simulation/ObstacleBlock.h"
#include <glm/glm.hpp>
#include <vector>

class WaterMesh;

class Renderer {
public:
    bool init();
    void beginFrame(const Camera& camera, int viewportW, int viewportH);
    void renderWater(WaterMesh& mesh);
    void renderObstacles(const std::vector<ObstacleBlock>& blocks, int selectedIdx = -1);
    void renderCursor(const glm::vec3& position, float radius, const glm::vec4& color, bool isActive = false);
    void endFrame();
    void destroy();

    // Public rendering params (editable from UI)
    bool wireframe = false;
    glm::vec3 lightDir = glm::normalize(glm::vec3(0.5f, 1.0f, 0.3f));
    glm::vec3 waterColor = glm::vec3(0.1f, 0.4f, 0.8f);
    glm::vec3 specularColor = glm::vec3(1.0f);
    float ambientStrength = 0.15f;
    float specularPower = 64.0f;
    glm::vec3 clearColor = glm::vec3(0.05f, 0.05f, 0.1f);

    ObstacleRenderer& getObstacleRenderer() { return obstacleRenderer; }

private:
    Shader waterShader;
    ObstacleRenderer obstacleRenderer;
    CursorRenderer cursorRenderer;

    glm::mat4 viewMatrix{1.0f};
    glm::mat4 projMatrix{1.0f};
    glm::vec3 cameraPos{0.0f};
};
