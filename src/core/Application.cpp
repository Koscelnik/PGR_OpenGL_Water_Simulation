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

    // ── Ocean Spectrum ──
    oceanParams.applyPreset(OceanPreset::Moderate);

    // ── Obstacle Manager ──
    obstacles.init();

    // ── Register baseline simulation method ──
    // Interactive 2D Wave Equation (physical waves + 3D block reflection)
    simulation.registerMethod<WaveEquationMethod>();

    int gridW = 128, gridH = 128;
    float spacing = 0.5f;
    simulation.init(gridW, gridH, spacing);
    waterMesh.init(gridW, gridH, spacing);

    // Apply initial scene mode camera & simulation overlay settings
    applySceneModeCamera(sceneMode);

    // Initial rasterization of obstacle blocks
    obstacles.rasterizeToGrid(obstacleGrid, gridW, gridH, spacing);
    simulation.setObstacleMask(obstacleGrid);

    // ── Register UI panels ──
    ui.init(window.getHandle());
    ui.addPanel<SimulationPanel>(simulation, waterMesh, obstacles, interaction, renderer,
                                 sceneMode, oceanParams, camera, boat);
    ui.addPanel<PerformancePanel>(renderer);

    // Timer
    timer.start();

    printf("\n======================================================\n");
    printf(" OpenGL Water Surface & Infinite Ocean Simulation\n");
    printf("======================================================\n");
    printf("Controls:\n");
    printf("  Right-click + drag : Orbit camera\n");
    printf("  WASD / Arrows      : Sail / fly across Infinite Ocean (Shift = boost)\n");
    printf("  Middle-click drag  : Pan horizontally across Ocean\n");
    printf("  Scroll wheel       : Zoom in / out\n");
    printf("  Left-click + drag  : Disturb local water surface (Local / Hybrid mode)\n");
    printf("  ESC                : Quit\n");
    printf("======================================================\n\n");
    return true;
}

void Application::applySceneModeCamera(WaterSceneMode mode) {
    if (mode == WaterSceneMode::InfiniteOcean) {
        if (!boat.isActive() || !boat.isThirdPersonCamera()) {
            camera.init(65.0f, 18.0f, 35.0f, glm::vec3(0.0f));
        }
        camera.nearPlane = 0.25f;
        camera.farPlane = 10000.0f;
        camera.maxDistance = 600.0f;
        camera.minPitch = 2.0f;
        camera.zoomSpeed = 4.0f;
        oceanParams.blendLocalWater = false;
        simulation.setAbsorbingBorder(false);
        simulation.setGridCenter(glm::vec2(0.0f));
        obstacles.markDirty();
    } else if (mode == WaterSceneMode::HybridOcean) {
        if (!boat.isActive() || !boat.isThirdPersonCamera()) {
            camera.init(38.0f, 28.0f, 35.0f, glm::vec3(0.0f));
        }
        camera.nearPlane = 0.25f;
        camera.farPlane = 10000.0f;
        camera.maxDistance = 450.0f;
        camera.minPitch = 2.0f;
        camera.zoomSpeed = 3.0f;
        oceanParams.blendLocalWater = true;
        simulation.setAbsorbingBorder(true);
        const float sp = simulation.getSpacing();
        glm::vec3 tgt = boat.isActive() ? boat.getPosition() : camera.getTarget();
        simulation.setGridCenter(glm::vec2(
            std::round(tgt.x / sp) * sp,
            std::round(tgt.z / sp) * sp
        ));
        obstacles.markDirty();
    } else {
        if (!boat.isActive() || !boat.isThirdPersonCamera()) {
            camera.init(42.0f, 38.0f, 45.0f, glm::vec3(0.0f));
        }
        camera.nearPlane = 0.1f;
        camera.farPlane = 500.0f;
        camera.maxDistance = 200.0f;
        camera.minPitch = 5.0f;
        camera.zoomSpeed = 2.0f;
        oceanParams.blendLocalWater = false;
        simulation.setAbsorbingBorder(false);
        simulation.setGridCenter(glm::vec2(0.0f));
        obstacles.markDirty();
    }

    if (boat.isActive() && boat.isThirdPersonCamera()) {
        boat.triggerCameraSnap();
    }
}

void Application::processInput() {
    if (window.isKeyPressed(GLFW_KEY_ESCAPE)) {
        glfwSetWindowShouldClose(window.getHandle(), true);
    }

    // If boat was spawned via UI while in InfiniteOcean, switch to HybridOcean so boat generates wakes
    if (boat.isActive() && boat.enableWake && sceneMode == WaterSceneMode::InfiniteOcean) {
        sceneMode = WaterSceneMode::HybridOcean;
    }

    if (sceneMode != lastSceneMode) {
        applySceneModeCamera(sceneMode);
        lastSceneMode = sceneMode;
        hasPrevHit = false;
    }

    isHoveringWater = false;
    isDisturbing = false;
    boatThrottle = 0.0f;
    boatSteer = 0.0f;
    boatBoost = false;

    const bool isOceanMode =
        (sceneMode == WaterSceneMode::InfiniteOcean) || (sceneMode == WaterSceneMode::HybridOcean);
    const bool allowLocalInteraction =
        (sceneMode == WaterSceneMode::LocalPool) ||
        (sceneMode == WaterSceneMode::HybridOcean) ||
        oceanParams.blendLocalWater ||
        (interaction.mode == InteractionMode::PlaceBoat);

    // Toggle third-person boat camera with C key
    bool cPressed = window.isKeyPressed(GLFW_KEY_C);
    if (cPressed && !lastCKeyState && !ui.wantCaptureKeyboard() && boat.isActive()) {
        boat.setThirdPersonCamera(!boat.isThirdPersonCamera());
    }
    lastCKeyState = cPressed;

    const bool drivingBoat = boat.isActive() && boat.isThirdPersonCamera();

    // Keyboard input: drive boat in 3rd person OR sail camera across ocean
    if (!ui.wantCaptureKeyboard()) {
        if (drivingBoat) {
            if (window.isKeyPressed(GLFW_KEY_W) || window.isKeyPressed(GLFW_KEY_UP))    boatThrottle += 1.0f;
            if (window.isKeyPressed(GLFW_KEY_S) || window.isKeyPressed(GLFW_KEY_DOWN))  boatThrottle -= 1.0f;
            if (window.isKeyPressed(GLFW_KEY_A) || window.isKeyPressed(GLFW_KEY_LEFT))  boatSteer += 1.0f;
            if (window.isKeyPressed(GLFW_KEY_D) || window.isKeyPressed(GLFW_KEY_RIGHT)) boatSteer -= 1.0f;
            boatBoost = window.isKeyPressed(GLFW_KEY_LEFT_SHIFT) ||
                        window.isKeyPressed(GLFW_KEY_RIGHT_SHIFT);
        } else if (isOceanMode) {
            float fwd = 0.0f;
            float right = 0.0f;
            if (window.isKeyPressed(GLFW_KEY_W) || window.isKeyPressed(GLFW_KEY_UP))    fwd += 1.0f;
            if (window.isKeyPressed(GLFW_KEY_S) || window.isKeyPressed(GLFW_KEY_DOWN))  fwd -= 1.0f;
            if (window.isKeyPressed(GLFW_KEY_D) || window.isKeyPressed(GLFW_KEY_RIGHT)) right += 1.0f;
            if (window.isKeyPressed(GLFW_KEY_A) || window.isKeyPressed(GLFW_KEY_LEFT))  right -= 1.0f;

            if (fwd != 0.0f || right != 0.0f) {
                float dt = std::min(timer.getDeltaTime(), 0.05f);
                float boost = (window.isKeyPressed(GLFW_KEY_LEFT_SHIFT) ||
                               window.isKeyPressed(GLFW_KEY_RIGHT_SHIFT)) ? 3.5f : 1.0f;
                float speed = std::max(12.0f, camera.getDistance() * 0.45f) * boost * dt;
                camera.panHorizontal(fwd, right, speed);
            }
        }
    }

    // Interaction & camera input (skip when ImGui captures mouse)
    if (!ui.wantCaptureMouse()) {
        double mx, my;
        window.getMousePosition(mx, my);

        // ── Camera Orbit (Right Mouse Button) & Ocean Pan (Middle Mouse Button) ──
        bool rmbDragging = window.isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT);
        bool mmbDragging = window.isMouseButtonPressed(GLFW_MOUSE_BUTTON_MIDDLE);

        float dx = 0.0f, dy = 0.0f;
        if (!firstMouse && (rmbDragging || mmbDragging)) {
            dx = static_cast<float>(mx - lastMouseX);
            dy = static_cast<float>(my - lastMouseY);
        }
        firstMouse = false;
        lastMouseX = mx;
        lastMouseY = my;

        if (drivingBoat) {
            if (rmbDragging) {
                boat.cameraOrbitYawOffset += dx * camera.sensitivity;
                boat.cameraPitch = std::clamp(boat.cameraPitch - dy * camera.sensitivity, camera.minPitch, 78.0f);
            }
            if (s_scrollDelta != 0.0f) {
                boat.cameraDistance = std::clamp(boat.cameraDistance - s_scrollDelta * 1.5f, 6.0f, 65.0f);
            }
        } else {
            camera.update(s_scrollDelta, dx, dy, rmbDragging);
            if (isOceanMode && mmbDragging) {
                camera.panByScreenDrag(dx, dy);
            }
        }

        // ── Mouse Raycast onto Water Plane / Wave Surface ──
        glm::vec3 hitPoint;
        if (allowLocalInteraction &&
            camera.castRayToPlane(static_cast<float>(mx), static_cast<float>(my),
                                  window.getWidth(), window.getHeight(), 0.0f, hitPoint)) {
            if (isOceanMode) {
                // Refine intersection onto displaced Gerstner wave height
                glm::vec3 camPos = camera.getPosition();
                for (int iter = 0; iter < 4; ++iter) {
                    glm::vec3 waveSurf = oceanParams.evaluateWaveSurface(hitPoint.x, hitPoint.z, oceanTime, camPos);
                    glm::vec3 refined;
                    if (!camera.castRayToPlane(static_cast<float>(mx), static_cast<float>(my),
                                               window.getWidth(), window.getHeight(), waveSurf.y, refined)) {
                        break;
                    }
                    hitPoint = refined;
                }
            }

            float halfW = (simulation.getGridWidth() - 1) * simulation.getSpacing() * 0.5f;
            float halfH = (simulation.getGridHeight() - 1) * simulation.getSpacing() * 0.5f;
            glm::vec2 localCenter = simulation.getGridCenter();

            bool insideZone = (interaction.mode == InteractionMode::PlaceBoat && isOceanMode) ||
                              (std::abs(hitPoint.x - localCenter.x) <= halfW + 1.0f &&
                               std::abs(hitPoint.z - localCenter.y) <= halfH + 1.0f);

            if (insideZone) {
                isHoveringWater = true;
                hoverWorldPos = isOceanMode
                    ? glm::vec3(hitPoint.x, hitPoint.y + 0.12f, hitPoint.z)
                    : hitPoint;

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
                } else if (interaction.mode == InteractionMode::PlaceBoat) {
                    hasPrevHit = false;
                    if (lmbJustPressed) {
                        if (sceneMode == WaterSceneMode::InfiniteOcean) {
                            sceneMode = WaterSceneMode::HybridOcean;
                            lastSceneMode = WaterSceneMode::HybridOcean;
                            applySceneModeCamera(sceneMode);
                        }
                        float initialYaw = camera.getYaw() + 180.0f;
                        glm::vec3 spawnPos(hitPoint.x, hitPoint.y, hitPoint.z);
                        for (int tries = 0; tries < 10; ++tries) {
                            bool blocked = false;
                            for (const auto& b : obstacles.getBlocks()) {
                                if (b.enabled && b.intersectsWater(spawnPos.x, spawnPos.z, 0.0f)) {
                                    blocked = true;
                                    break;
                                }
                            }
                            if (!blocked) break;
                            spawnPos.z += 2.0f;
                        }
                        boat.spawn(spawnPos, initialYaw);
                        if (sceneMode == WaterSceneMode::HybridOcean) {
                            const float sp = simulation.getSpacing();
                            simulation.setGridCenter(glm::vec2(
                                std::round(spawnPos.x / sp) * sp,
                                std::round(spawnPos.z / sp) * sp
                            ));
                            obstacles.markDirty();
                        }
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
    float dt = timer.getDeltaTime();

    const bool isOceanMode =
        (sceneMode == WaterSceneMode::InfiniteOcean) || (sceneMode == WaterSceneMode::HybridOcean);

    if (isOceanMode) {
        renderer.lightDir = oceanParams.getSunDirection();
        if (!oceanParams.paused) {
            oceanTime += std::min(dt, 0.05f) * oceanParams.timeScale;
        }
    }

    const bool runLocalSim =
        (sceneMode == WaterSceneMode::LocalPool) ||
        (sceneMode == WaterSceneMode::HybridOcean) ||
        oceanParams.blendLocalWater;

    // 1. Update controllable boat physics & buoyancy
    if (boat.isActive()) {
        float halfW = (simulation.getGridWidth() - 1) * simulation.getSpacing() * 0.5f;
        float halfH = (simulation.getGridHeight() - 1) * simulation.getSpacing() * 0.5f;

        auto sampleHeight = [&](float x, float z) -> float {
            if (sceneMode == WaterSceneMode::LocalPool) {
                return simulation.sampleHeightAt(x, z);
            }
            float oceanH = oceanParams.evaluateWaveSurface(x, z, oceanTime, camera.getPosition()).y;
            float localH = oceanParams.blendLocalWater
                ? simulation.sampleHeightAt(x, z) * oceanParams.localRippleScale * 0.30f
                : 0.0f;
            return oceanH + localH;
        };

        boat.update(dt, boatThrottle, boatSteer, boatBoost, sampleHeight,
                    obstacles.getBlocks(), sceneMode == WaterSceneMode::LocalPool, halfW, halfH);

        if (boat.isThirdPersonCamera()) {
            bool snap = boat.consumeCameraSnap();
            camera.followThirdPerson(boat.getCameraLookTarget(),
                                     boat.getIdealCameraYaw(),
                                     boat.cameraPitch,
                                     boat.cameraDistance,
                                     dt,
                                     snap);
        }
    }

    // 2. Keep local distortion grid centered on boat / camera target in Hybrid Ocean mode
    if (sceneMode == WaterSceneMode::HybridOcean) {
        const float sp = simulation.getSpacing();
        glm::vec3 anchor = boat.isActive() ? boat.getPosition() : camera.getTarget();
        glm::vec2 curCenter = simulation.getGridCenter();
        int dxCells = static_cast<int>(std::round((anchor.x - curCenter.x) / sp));
        int dzCells = static_cast<int>(std::round((anchor.z - curCenter.y) / sp));
        if (dxCells != 0 || dzCells != 0) {
            simulation.shiftGrid(dxCells, dzCells);
            simulation.setGridCenter(curCenter + glm::vec2(dxCells * sp, dzCells * sp));
            obstacles.markDirty();
        }
    }

    // 3. Rasterize obstacles, emit boat wakes & advance local wave equation
    if (runLocalSim) {
        glm::vec2 localCenter = simulation.getGridCenter();
        Profiler::instance().beginSection("Obstacles");
        if (obstacles.isDirty()) {
            obstacles.rasterizeToGrid(obstacleGrid,
                                     simulation.getGridWidth(),
                                     simulation.getGridHeight(),
                                     simulation.getSpacing(),
                                     0.0f,
                                     localCenter.x,
                                     localCenter.y);
            simulation.setObstacleMask(obstacleGrid);
        }
        Profiler::instance().endSection("Obstacles");

        if (boat.isActive()) {
            boat.emitWake(simulation, dt, timer.getTotalTime(), boatThrottle);
        }

        Profiler::instance().beginSection("Simulation");
        simulation.update(dt, timer.getTotalTime());
        if (sceneMode == WaterSceneMode::LocalPool) {
            waterMesh.updateHeights(simulation.getHeightMap());
        } else {
            renderer.getOceanRenderer().updateLocalHeightTexture(
                simulation.getHeightMap(),
                simulation.getGridWidth(),
                simulation.getGridHeight());
        }
        Profiler::instance().endSection("Simulation");
    }
}

void Application::render() {
    Profiler::instance().beginSection("Render");
    renderer.beginFrame(camera, window.getWidth(), window.getHeight());

    auto getCursorColor = [&](InteractionMode m) {
        if (m == InteractionMode::DisturbWater) return glm::vec4(0.2f, 0.82f, 1.0f, 0.95f);
        if (m == InteractionMode::PlaceBlock)   return glm::vec4(1.0f, 0.70f, 0.2f, 0.95f);
        return glm::vec4(0.25f, 0.95f, 0.45f, 0.95f); // PlaceBoat = bright emerald
    };

    if (sceneMode == WaterSceneMode::LocalPool) {
        // 1. Render 3D Rotated & Sized Obstacle Blocks & Boat (OPAQUE FIRST!)
        renderer.renderObstacles(obstacles.getBlocks(), obstacles.getSelectedBlockIndex());
        renderer.renderBoat(boat);

        // 2. Render Water Surface (TRANSLUCENT SECOND!)
        renderer.renderWater(waterMesh, timer.getTotalTime());

        // 3. Render Polished Surface Cursor
        if (isHoveringWater && interaction.showCursor && !ui.wantCaptureMouse()) {
            renderer.renderCursor(hoverWorldPos, interaction.brushRadius,
                                  getCursorColor(interaction.mode), isDisturbing);
        }
    } else {
        float halfW = (simulation.getGridWidth() - 1) * simulation.getSpacing() * 0.5f;
        float halfH = (simulation.getGridHeight() - 1) * simulation.getSpacing() * 0.5f;
        bool showLocal = (sceneMode == WaterSceneMode::HybridOcean) || oceanParams.blendLocalWater;

        // 1. Procedural atmospheric sky dome
        renderer.renderSky(oceanParams);

        // 2. Optional 3D obstacle blocks + controllable boat
        if (showLocal) {
            renderer.renderObstacles(obstacles.getBlocks(), obstacles.getSelectedBlockIndex());
        }
        renderer.renderBoat(boat);

        // 3. Infinite tessellated ocean surface (with overlaid local wave distortion when enabled)
        renderer.renderOcean(oceanParams, oceanTime, simulation.getGridCenter(), halfW, halfH);

        // 4. Floating surface cursor in hybrid / boat-placement mode
        if ((showLocal || interaction.mode == InteractionMode::PlaceBoat) &&
            isHoveringWater && interaction.showCursor && !ui.wantCaptureMouse()) {
            renderer.renderCursor(hoverWorldPos, interaction.brushRadius,
                                  getCursorColor(interaction.mode), isDisturbing);
        }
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
