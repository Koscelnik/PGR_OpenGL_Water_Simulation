#pragma once
#include "renderer/Shader.h"
#include "renderer/Camera.h"
#include "renderer/ObstacleRenderer.h"
#include "renderer/CursorRenderer.h"
#include "renderer/SkyRenderer.h"
#include "renderer/OceanRenderer.h"
#include "simulation/ObstacleBlock.h"
#include "ocean/OceanParams.h"
#include <glm/glm.hpp>
#include <vector>

class WaterMesh;
class BoatController;

class Renderer {
public:
    bool init();
    void beginFrame(const Camera& camera, int viewportW, int viewportH);
    void renderSky(const OceanParams& params);
    void renderOcean(const OceanParams& params, float totalTime,
                     const glm::vec2& localCenter, float localHalfW, float localHalfH);
    void renderWater(WaterMesh& mesh, float totalTime = 0.0f);
    void renderObstacles(const std::vector<ObstacleBlock>& blocks, int selectedIdx = -1);
    void renderObstaclePreview(const ObstacleBlock& previewBlock);
    void setBoatWake(const BoatController& boat);
    void renderBoat(const BoatController& boat);
    void renderCursor(const glm::vec3& position, float radius, const glm::vec4& color, bool isActive = false);
    void endFrame();
    void destroy();

    // Public rendering params (editable from UI)
    bool wireframe = false;
    bool msaaEnabled = true;
    glm::vec3 lightDir = glm::normalize(glm::vec3(0.5f, 1.0f, 0.3f));
    glm::vec3 waterColor = glm::vec3(0.1f, 0.4f, 0.8f);
    glm::vec3 specularColor = glm::vec3(1.0f);
    float ambientStrength = 0.15f;
    float specularPower = 64.0f;
    glm::vec3 clearColor = glm::vec3(0.05f, 0.05f, 0.1f);

    // Local Water fragment shader options (fake micro-ripples & sharp-wave foam)
    LocalWaterShaderMode localShaderMode = LocalWaterShaderMode::Combined;
    float localMicroRippleStrength = 0.35f;
    float localMicroRippleScale    = 1.80f;
    float localFoamThreshold       = 0.55f;
    float localFoamIntensity       = 0.61f;
    glm::vec3 localFoamColor       = glm::vec3(0.94f, 0.97f, 1.0f);

    ObstacleRenderer& getObstacleRenderer() { return obstacleRenderer; }
    OceanRenderer& getOceanRenderer() { return oceanRenderer; }

private:
    Shader waterShader;
    Shader waterRipplesShader;
    Shader waterFoamShader;
    Shader waterDetailedFoamShader;
    ObstacleRenderer obstacleRenderer;
    CursorRenderer cursorRenderer;
    SkyRenderer skyRenderer;
    OceanRenderer oceanRenderer;

    glm::mat4 viewMatrix{1.0f};
    glm::mat4 projMatrix{1.0f};
    glm::vec3 cameraPos{0.0f};

    glm::vec4 boatWakePoints[48]{};
    int boatWakeCount = 0;
    glm::vec4 boatWakeBounds{0.0f};
};
