#pragma once
#include "core/Window.h"
#include "core/Timer.h"
#include "renderer/Camera.h"
#include "renderer/Renderer.h"
#include "simulation/WaterSimulation.h"
#include "simulation/WaterMesh.h"
#include "simulation/ObstacleManager.h"
#include "simulation/InteractionSettings.h"
#include "simulation/BoatController.h"
#include "ocean/OceanParams.h"
#include "ui/UIManager.h"

class Application {
public:
    bool init(int width, int height, const char* title);
    void run();
    void shutdown();

private:
    void processInput();
    void update();
    void render();
    void applySceneModeCamera(WaterSceneMode mode);

    static void scrollCallback(GLFWwindow* w, double xoff, double yoff);

    Window              window;
    Timer               timer;
    Camera              camera;
    Renderer            renderer;
    WaterSimulation     simulation;
    WaterMesh           waterMesh;
    ObstacleManager     obstacles;
    UIManager           ui;
    InteractionSettings interaction;

    WaterSceneMode      sceneMode = WaterSceneMode::HybridOcean;
    WaterSceneMode      lastSceneMode = WaterSceneMode::HybridOcean;
    OceanParams         oceanParams;
    float               oceanTime = 0.0f;
    BoatController      boat;

    // Boat driving input per frame
    float     boatThrottle = 0.0f;
    float     boatSteer = 0.0f;
    bool      boatBoost = false;
    bool      lastCKeyState = false;

    // Mouse & interaction state
    double    lastMouseX = 0, lastMouseY = 0;
    float     scrollDelta = 0.0f;
    bool      firstMouse = true;
    glm::vec3 hoverWorldPos{0.0f};
    glm::vec3 prevHitPoint{0.0f};
    bool      hasPrevHit = false;
    bool      isHoveringWater = false;
    bool      isDisturbing = false;
    bool      lastLmbState = false;

    // Obstacle cursor manipulation state
    bool      isManipulatingObstacle = false;
    glm::vec3 obstacleDragStartWorld{0.0f};
    glm::vec3 obstacleDragOffset{0.0f};
    glm::vec3 obstacleStartRot{0.0f};
    glm::vec3 obstacleStartScale{1.0f};
    float     obstacleDragAccumX = 0.0f;
    float     obstacleDragAccumY = 0.0f;
    bool      lastDelKeyState = false;
    bool      lastQKeyState = false;
    bool      lastEKeyState = false;

    glm::vec2 localGridDriftOffset{0.0f};

    std::vector<uint8_t> obstacleGrid;
};
