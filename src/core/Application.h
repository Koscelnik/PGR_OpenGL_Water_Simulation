#pragma once
#include "core/Window.h"
#include "core/Timer.h"
#include "renderer/Camera.h"
#include "renderer/Renderer.h"
#include "simulation/WaterSimulation.h"
#include "simulation/WaterMesh.h"
#include "simulation/ObstacleManager.h"
#include "simulation/InteractionSettings.h"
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

    std::vector<uint8_t> obstacleGrid;
};
