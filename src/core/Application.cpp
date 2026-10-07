#include "core/Application.h"
#include "ui/SimulationPanel.h"
#include "ui/PerformancePanel.h"
#include "debug/Profiler.h"
#include "simulation/methods/WaveEquationMethod.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <cmath>
#include <algorithm>

// ── Static scroll accumulator ──
static float s_scrollDelta = 0.0f;

void Application::scrollCallback(GLFWwindow* /*w*/, double /*xoff*/, double yoff) {
    s_scrollDelta += static_cast<float>(yoff);
}

bool Application::init(int width, int height, const char* title) {
    // Window & OpenGL context
    if (!window.init(width, height, title)) return false;
    glfwSetScrollCallback(window.getHandle(), scrollCallback);

    // Camera
    camera.init(42.0f, 38.0f, 45.0f, glm::vec3(0.0f));

    // Renderer
    if (!renderer.init()) {
        fprintf(stderr, "Failed to initialize renderer\n");
        return false;
    }

    // ── Obstacle Manager ──
    obstacles.init();

    // ── Register baseline simulation method ──
    // Interactive 2D Wave Equation (physical waves + 3D block reflection)
    simulation.registerMethod<WaveEquationMethod>();

    int gridW = 128, gridH = 128;
    float spacing = 0.5f;
    simulation.init(gridW, gridH, spacing);
    waterMesh.init(gridW, gridH, spacing);

    // Initial rasterization of obstacle blocks
    obstacles.rasterizeToGrid(obstacleGrid, gridW, gridH, spacing);
    simulation.setObstacleMask(obstacleGrid);

    // ── Register UI panels ──
    ui.init(window.getHandle());
    ui.addPanel<SimulationPanel>(simulation, waterMesh, obstacles, interaction, renderer);
    ui.addPanel<PerformancePanel>(renderer);

    // Timer
    timer.start();

    printf("\n======================================================\n");
    printf(" OpenGL Water Surface & 3D Obstacle Simulation Base\n");
    printf("======================================================\n");
    printf("Controls:\n");
    printf("  Left-click + drag  : Disturb water surface (smooth ripples)\n");
    printf("  Right-click + drag : Orbit camera\n");
    printf("  Scroll wheel       : Zoom in / out\n");
    printf("  UI Panel           : Place, scale and rotate 3D blocks in all dimensions\n");
    printf("  ESC                : Quit\n");
    printf("======================================================\n\n");
    return true;
}

void Application::processInput() {
    if (window.isKeyPressed(GLFW_KEY_ESCAPE)) {
        glfwSetWindowShouldClose(window.getHandle(), true);
    }

    isHoveringWater = false;
    isDisturbing = false;

    // Interaction & camera input (skip when ImGui captures mouse)
    if (!ui.wantCaptureMouse()) {
        double mx, my;
        window.getMousePosition(mx, my);

        // ── Camera Orbit (Right Mouse Button) ──
        bool rmbDragging = window.isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT);

        float dx = 0.0f, dy = 0.0f;
        if (!firstMouse && rmbDragging) {
            dx = static_cast<float>(mx - lastMouseX);
            dy = static_cast<float>(my - lastMouseY);
        }
        firstMouse = false;
        lastMouseX = mx;
        lastMouseY = my;

        camera.update(s_scrollDelta, dx, dy, rmbDragging);

        // ── Mouse Raycast onto Water Plane (Y = 0) ──
        glm::vec3 hitPoint;
        if (camera.castRayToPlane(static_cast<float>(mx), static_cast<float>(my),
                                  window.getWidth(), window.getHeight(), 0.0f, hitPoint)) {
            float halfW = (simulation.getGridWidth() - 1) * simulation.getSpacing() * 0.5f;
            float halfH = (simulation.getGridHeight() - 1) * simulation.getSpacing() * 0.5f;

            if (std::abs(hitPoint.x) <= halfW + 1.0f && std::abs(hitPoint.z) <= halfH + 1.0f) {
                isHoveringWater = true;
                hoverWorldPos = hitPoint;

                bool lmbPressed = window.isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
                bool lmbJustPressed = lmbPressed && !lastLmbState;

                if (interaction.mode == InteractionMode::DisturbWater) {
                    if (lmbPressed) {
                        isDisturbing = true;
                        float dt = std::max(timer.getDeltaTime(), 0.016f);
                        float impulse = interaction.disturbanceStrength * dt * 4.0f;

                        // Interpolate along mouse movement line for smooth continuous wake without dots
                        if (hasPrevHit) {
                            float moveDist = glm::distance(hitPoint, prevHitPoint);
                            int subSteps = std::max(1, static_cast<int>(std::ceil(moveDist / (interaction.brushRadius * 0.3f))));
                            subSteps = std::min(subSteps, 6);

                            for (int i = 1; i <= subSteps; ++i) {
                                float t = static_cast<float>(i) / static_cast<float>(subSteps);
                                glm::vec3 p = glm::mix(prevHitPoint, hitPoint, t);
                                simulation.addDisturbance(p.x, p.z, interaction.brushRadius, impulse / static_cast<float>(subSteps));
                            }
                        } else {
                            simulation.addDisturbance(hitPoint.x, hitPoint.z, interaction.brushRadius, impulse);
                        }

                        prevHitPoint = hitPoint;
                        hasPrevHit = true;
                    } else {
                        hasPrevHit = false;
                    }
                } else if (interaction.mode == InteractionMode::PlaceBlock) {
                    hasPrevHit = false;
                    if (lmbJustPressed) {
                        // Place a new block centered at clicked position
                        obstacles.addBlock(glm::vec3(hitPoint.x, 0.6f, hitPoint.z),
                                           glm::vec3(6.0f, 1.8f, 2.5f),
                                           glm::vec3(0.0f));
                        obstacles.markDirty();
                    }
                }

                lastLmbState = lmbPressed;
            } else {
                hasPrevHit = false;
                lastLmbState = window.isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
            }
        } else {
            hasPrevHit = false;
            lastLmbState = window.isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
        }
    } else {
        hasPrevHit = false;
        lastLmbState = false;
    }

    s_scrollDelta = 0.0f;
}

void Application::update() {
    timer.update();

    Profiler::instance().beginSection("Obstacles");
    if (obstacles.isDirty()) {
        obstacles.rasterizeToGrid(obstacleGrid,
                                 simulation.getGridWidth(),
                                 simulation.getGridHeight(),
                                 simulation.getSpacing());
        simulation.setObstacleMask(obstacleGrid);
    }
    Profiler::instance().endSection("Obstacles");

    Profiler::instance().beginSection("Simulation");
    simulation.update(timer.getDeltaTime(), timer.getTotalTime());
    waterMesh.updateHeights(simulation.getHeightMap());
    Profiler::instance().endSection("Simulation");
}

void Application::render() {
    Profiler::instance().beginSection("Render");
    renderer.beginFrame(camera, window.getWidth(), window.getHeight());

    // 1. Render 3D Rotated & Sized Obstacle Blocks (OPAQUE FIRST!)
    renderer.renderObstacles(obstacles.getBlocks(), obstacles.getSelectedBlockIndex());

    // 2. Render Water Surface (TRANSLUCENT SECOND!)
    renderer.renderWater(waterMesh);

    // 3. Render Polished Surface Cursor
    if (isHoveringWater && interaction.showCursor && !ui.wantCaptureMouse()) {
        glm::vec4 cursorColor;
        if (interaction.mode == InteractionMode::DisturbWater) {
            cursorColor = glm::vec4(0.2f, 0.82f, 1.0f, 0.95f); // Cyan
        } else {
            cursorColor = glm::vec4(1.0f, 0.70f, 0.2f, 0.95f); // Orange / Gold
        }
        renderer.renderCursor(hoverWorldPos, interaction.brushRadius, cursorColor, isDisturbing);
    }

    Profiler::instance().endSection("Render");

    Profiler::instance().beginSection("UI");
    ui.beginFrame();
    ui.render();
    ui.endFrame();
    Profiler::instance().endSection("UI");
}

void Application::run() {
    while (!window.shouldClose()) {
        Profiler::instance().beginFrame();

        window.pollEvents();
        processInput();
        update();
        render();

        Profiler::instance().endFrame();
        window.swapBuffers();
    }
}

void Application::shutdown() {
    waterMesh.destroy();
    renderer.destroy();
    ui.destroy();
    window.destroy();
}
