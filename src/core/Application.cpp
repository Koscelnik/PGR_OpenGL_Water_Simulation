#include "core/Application.h"
#include "ui/PerformancePanel.h"
#include "ui/TessellationPanel.h"
#include "ui/LocalSimulationPanel.h"
#include "ui/GlobalSimulationPanel.h"
#include "ui/FragmentShadersPanel.h"
#include "ui/WaterInteractionPanel.h"
#include "ui/ObstaclesPanel.h"
#include "ui/ColorsPresetsPanel.h"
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
    ui.setSceneModePtr(&sceneMode);

    ui.addPanel<PerformancePanel>(renderer, window, oceanParams, waterMesh, obstacles, sceneMode)
        .setDefaultLayout(true, 1240.0f, 32.0f, 345.0f);
    ui.addPanel<TessellationPanel>(renderer, oceanParams, camera, sceneMode)
        .setDefaultLayout(false, 375.0f, 32.0f, 340.0f);
    ui.addPanel<LocalSimulationPanel>(simulation, waterMesh, obstacles, oceanParams, sceneMode)
        .setDefaultLayout(false, 375.0f, 32.0f, 340.0f);
    ui.addPanel<GlobalSimulationPanel>(oceanParams, camera, sceneMode)
        .setDefaultLayout(false, 375.0f, 32.0f, 340.0f);
    ui.addPanel<FragmentShadersPanel>(renderer, oceanParams, sceneMode)
        .setDefaultLayout(false, 730.0f, 32.0f, 340.0f);
    ui.addPanel<WaterInteractionPanel>(interaction, boat, obstacles, camera, sceneMode)
        .setDefaultLayout(true, 15.0f, 32.0f, 345.0f);
    ui.addPanel<ObstaclesPanel>(obstacles, interaction, camera, sceneMode)
        .setDefaultLayout(true, 15.0f, 420.0f, 345.0f);
    ui.addPanel<ColorsPresetsPanel>(oceanParams, renderer)
        .setDefaultLayout(false, 730.0f, 32.0f, 350.0f);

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
    localGridDriftOffset = glm::vec2(0.0f);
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
        (interaction.mode == InteractionMode::PlaceBoat) ||
        interaction.isObstacleMode();

    // Toggle third-person boat camera with C key
    bool cPressed = window.isKeyPressed(GLFW_KEY_C);
    if (cPressed && !lastCKeyState && !ui.wantCaptureKeyboard() && boat.isActive()) {
        boat.setThirdPersonCamera(!boat.isThirdPersonCamera());
    }
    lastCKeyState = cPressed;

    const bool drivingBoat = boat.isActive() && boat.isThirdPersonCamera();

    auto wrapAngleDeg = [](float a) -> float {
        a = std::fmod(a + 180.0f, 360.0f);
        if (a < 0.0f) a += 360.0f;
        return a - 180.0f;
    };

    // Obstacle keyboard shortcuts (Delete / Backspace, Q / E rotate)
    bool delPressed = window.isKeyPressed(GLFW_KEY_DELETE) || window.isKeyPressed(GLFW_KEY_BACKSPACE);
    bool qPressed   = window.isKeyPressed(GLFW_KEY_Q);
    bool ePressed   = window.isKeyPressed(GLFW_KEY_E);

    if (!ui.wantCaptureKeyboard() && !drivingBoat && interaction.isObstacleMode()) {
        if (delPressed && !lastDelKeyState && obstacles.getSelectedBlockIndex() >= 0) {
            obstacles.removeBlock(obstacles.getSelectedBlockIndex());
            isManipulatingObstacle = false;
        }
        float rotStep = 0.0f;
        if (qPressed && !lastQKeyState) rotStep += 15.0f;
        if (ePressed && !lastEKeyState) rotStep -= 15.0f;
        if (rotStep != 0.0f) {
            if (interaction.mode == InteractionMode::ObstaclePlace && !isManipulatingObstacle) {
                interaction.newBlockYaw = wrapAngleDeg(interaction.newBlockYaw + rotStep);
            } else if (auto* blk = obstacles.getSelectedBlock()) {
                blk->rotation.y = wrapAngleDeg(blk->rotation.y + rotStep);
                obstacles.markDirty();
            }
        }
    }
    lastDelKeyState = delPressed;
    lastQKeyState   = qPressed;
    lastEKeyState   = ePressed;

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
        if (!firstMouse) {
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

        // ── Mouse Raycast onto Water Plane / Wave Surface & 3D Obstacle Cursor ──
        bool lmbPressed = window.isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
        bool lmbJustPressed = lmbPressed && !lastLmbState;
        bool shiftHeld = window.isKeyPressed(GLFW_KEY_LEFT_SHIFT) ||
                         window.isKeyPressed(GLFW_KEY_RIGHT_SHIFT);

        auto snapGridVal = [&](float v) -> float {
            if (!interaction.snapToGrid || interaction.gridSnapSize <= 1e-4f) return v;
            return std::round(v / interaction.gridSnapSize) * interaction.gridSnapSize;
        };
        auto snapAngleVal = [&](float a) -> float {
            if (!interaction.angleSnap || interaction.angleSnapDeg <= 1e-4f) return a;
            return std::round(a / interaction.angleSnapDeg) * interaction.angleSnapDeg;
        };

        glm::vec3 hitPoint(0.0f);
        bool hitWaterPlane = false;
        if (allowLocalInteraction &&
            camera.castRayToPlane(static_cast<float>(mx), static_cast<float>(my),
                                  window.getWidth(), window.getHeight(), 0.0f, hitPoint)) {
            hitWaterPlane = true;
            if (isOceanMode && !interaction.isObstacleMode()) {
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
        }

        if (hitWaterPlane) {
            float halfW = (simulation.getGridWidth() - 1) * simulation.getSpacing() * 0.5f;
            float halfH = (simulation.getGridHeight() - 1) * simulation.getSpacing() * 0.5f;
            glm::vec2 localCenter = simulation.getGridCenter();

            bool insideZone = (interaction.mode == InteractionMode::PlaceBoat && isOceanMode) ||
                              interaction.isObstacleMode() ||
                              (std::abs(hitPoint.x - localCenter.x) <= halfW + 1.0f &&
                               std::abs(hitPoint.z - localCenter.y) <= halfH + 1.0f);

            if (insideZone) {
                isHoveringWater = true;
                hoverWorldPos = (isOceanMode && !interaction.isObstacleMode())
                    ? glm::vec3(hitPoint.x, hitPoint.y + 0.12f, hitPoint.z)
                    : hitPoint;
            }
        }

        if (interaction.isObstacleMode()) {
            hasPrevHit = false;
            if (!lmbPressed) {
                isManipulatingObstacle = false;
            }

            glm::vec3 rayOrigin(0.0f), rayDir(0.0f);
            bool hasRay = camera.getRay(static_cast<float>(mx), static_cast<float>(my),
                                        window.getWidth(), window.getHeight(), rayOrigin, rayDir);

            if (interaction.mode == InteractionMode::ObstaclePlace) {
                if (lmbJustPressed && isHoveringWater) {
                    if (sceneMode == WaterSceneMode::InfiniteOcean) {
                        sceneMode = WaterSceneMode::HybridOcean;
                        lastSceneMode = WaterSceneMode::HybridOcean;
                        applySceneModeCamera(sceneMode);
                    }
                    glm::vec3 placePos(snapGridVal(hitPoint.x), interaction.newBlockHeightY, snapGridVal(hitPoint.z));
                    obstacles.addBlock(placePos,
                                       interaction.newBlockSize,
                                       glm::vec3(0.0f, interaction.newBlockYaw, 0.0f),
                                       interaction.newBlockColor);
                    obstacles.markDirty();
                    obstacleDragStartWorld = hitPoint;
                    isManipulatingObstacle = true;
                } else if (lmbPressed && isManipulatingObstacle && hitWaterPlane) {
                    float dist = glm::distance(glm::vec2(obstacleDragStartWorld.x, obstacleDragStartWorld.z),
                                               glm::vec2(hitPoint.x, hitPoint.z));
                    if (dist > 0.8f) {
                        if (auto* blk = obstacles.getSelectedBlock()) {
                            glm::vec3 mid = 0.5f * (obstacleDragStartWorld + hitPoint);
                            blk->position.x = snapGridVal(mid.x);
                            blk->position.z = snapGridVal(mid.z);

                            float yawRad = glm::radians(blk->rotation.y);
                            glm::vec2 rightDir(std::cos(yawRad), -std::sin(yawRad));
                            glm::vec2 fwdDir(std::sin(yawRad), std::cos(yawRad));
                            glm::vec2 delta(hitPoint.x - obstacleDragStartWorld.x,
                                            hitPoint.z - obstacleDragStartWorld.z);

                            float sx = std::clamp(std::abs(glm::dot(delta, rightDir)), 0.8f, 40.0f);
                            float sz = std::clamp(std::abs(glm::dot(delta, fwdDir)), 0.8f, 40.0f);
                            if (interaction.snapToGrid && interaction.gridSnapSize > 1e-4f) {
                                sx = std::max(0.8f, snapGridVal(sx));
                                sz = std::max(0.8f, snapGridVal(sz));
                            }
                            blk->scale.x = sx;
                            blk->scale.z = sz;
                            obstacles.markDirty();
                        }
                    }
                }
            } else if (interaction.mode == InteractionMode::ObstacleMove) {
                if (lmbJustPressed && hasRay) {
                    int hitIdx = obstacles.pickBlock(rayOrigin, rayDir);
                    if (hitIdx >= 0) {
                        obstacles.setSelectedBlockIndex(hitIdx);
                        if (auto* blk = obstacles.getSelectedBlock()) {
                            obstacleDragOffset = hitWaterPlane
                                ? glm::vec3(blk->position.x - hitPoint.x, 0.0f, blk->position.z - hitPoint.z)
                                : glm::vec3(0.0f);
                            isManipulatingObstacle = true;
                        }
                    }
                } else if (lmbPressed && isManipulatingObstacle) {
                    if (auto* blk = obstacles.getSelectedBlock()) {
                        if (shiftHeld) {
                            blk->position.y = std::clamp(blk->position.y - dy * 0.05f, -5.0f, 15.0f);
                            obstacles.markDirty();
                        } else if (hitWaterPlane) {
                            blk->position.x = snapGridVal(hitPoint.x + obstacleDragOffset.x);
                            blk->position.z = snapGridVal(hitPoint.z + obstacleDragOffset.z);
                            obstacles.markDirty();
                        }
                    }
                }
            } else if (interaction.mode == InteractionMode::ObstacleRotate) {
                if (lmbJustPressed && hasRay) {
                    int hitIdx = obstacles.pickBlock(rayOrigin, rayDir);
                    if (hitIdx >= 0) {
                        obstacles.setSelectedBlockIndex(hitIdx);
                    }
                    if (auto* blk = obstacles.getSelectedBlock()) {
                        obstacleStartRot = blk->rotation;
                        obstacleDragAccumX = 0.0f;
                        obstacleDragAccumY = 0.0f;
                        isManipulatingObstacle = true;
                    }
                } else if (lmbPressed && isManipulatingObstacle) {
                    if (auto* blk = obstacles.getSelectedBlock()) {
                        obstacleDragAccumX += dx;
                        obstacleDragAccumY += dy;
                        if (shiftHeld) {
                            blk->rotation.x = wrapAngleDeg(snapAngleVal(obstacleStartRot.x - obstacleDragAccumY * 0.5f));
                            blk->rotation.z = wrapAngleDeg(snapAngleVal(obstacleStartRot.z + obstacleDragAccumX * 0.5f));
                        } else {
                            blk->rotation.y = wrapAngleDeg(snapAngleVal(obstacleStartRot.y + obstacleDragAccumX * 0.6f));
                        }
                        obstacles.markDirty();
                    }
                }
            } else if (interaction.mode == InteractionMode::ObstacleScale) {
                if (lmbJustPressed && hasRay) {
                    int hitIdx = obstacles.pickBlock(rayOrigin, rayDir);
                    if (hitIdx >= 0) {
                        obstacles.setSelectedBlockIndex(hitIdx);
                    }
                    if (auto* blk = obstacles.getSelectedBlock()) {
                        obstacleStartScale = blk->scale;
                        obstacleDragAccumX = 0.0f;
                        obstacleDragAccumY = 0.0f;
                        isManipulatingObstacle = true;
                    }
                } else if (lmbPressed && isManipulatingObstacle) {
                    if (auto* blk = obstacles.getSelectedBlock()) {
                        obstacleDragAccumX += dx;
                        obstacleDragAccumY += dy;
                        if (shiftHeld) {
                            blk->scale.y = std::clamp(obstacleStartScale.y - obstacleDragAccumY * 0.04f, 0.3f, 30.0f);
                        } else {
                            blk->scale.x = std::clamp(obstacleStartScale.x + obstacleDragAccumX * 0.05f, 0.3f, 40.0f);
                            blk->scale.z = std::clamp(obstacleStartScale.z - obstacleDragAccumY * 0.05f, 0.3f, 40.0f);
                        }
                        obstacles.markDirty();
                    }
                }
            } else if (interaction.mode == InteractionMode::ObstacleDelete) {
                if (lmbJustPressed && hasRay) {
                    int hitIdx = obstacles.pickBlock(rayOrigin, rayDir);
                    if (hitIdx >= 0) {
                        obstacles.removeBlock(hitIdx);
                    }
                }
            }
            lastLmbState = lmbPressed;
        } else if (isHoveringWater) {
            isManipulatingObstacle = false;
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
            isManipulatingObstacle = false;
            lastLmbState = lmbPressed;
        }
    } else {
        hasPrevHit = false;
        isManipulatingObstacle = false;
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

    // 2. Keep local distortion grid drifted behind boat (or centered on camera) in Hybrid Ocean mode
    if (sceneMode == WaterSceneMode::HybridOcean) {
        const float sp = simulation.getSpacing();
        const float halfW = (simulation.getGridWidth() - 1) * sp * 0.5f;
        const float halfH = (simulation.getGridHeight() - 1) * sp * 0.5f;

        glm::vec2 desiredOffset(0.0f);
        if (boat.isActive()) {
            glm::vec3 fwd = boat.getForward();
            float maxOffset = std::min(halfW, halfH) * 0.58f;
            if (boat.getSpeed() >= -0.5f) {
                float speedFactor = std::clamp(0.35f + 0.65f * (boat.getSpeed() / 4.5f), 0.35f, 1.0f);
                desiredOffset = -glm::vec2(fwd.x, fwd.z) * (maxOffset * speedFactor);
            } else {
                desiredOffset = glm::vec2(fwd.x, fwd.z) * (maxOffset * 0.35f);
            }
        }

        float driftLerp = 1.0f - std::exp(-2.5f * std::min(dt, 0.05f));
        localGridDriftOffset += (desiredOffset - localGridDriftOffset) * driftLerp;
        localGridDriftOffset.x = std::clamp(localGridDriftOffset.x, -halfW * 0.60f, halfW * 0.60f);
        localGridDriftOffset.y = std::clamp(localGridDriftOffset.y, -halfH * 0.60f, halfH * 0.60f);

        glm::vec3 anchor = boat.isActive() ? boat.getPosition() : camera.getTarget();
        glm::vec2 targetCenter = glm::vec2(anchor.x, anchor.z) + localGridDriftOffset;
        glm::vec2 curCenter = simulation.getGridCenter();
        int dxCells = static_cast<int>(std::round((targetCenter.x - curCenter.x) / sp));
        int dzCells = static_cast<int>(std::round((targetCenter.y - curCenter.y) / sp));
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
    renderer.setBoatWake(boat);

    auto getCursorColor = [&](InteractionMode m) {
        switch (m) {
        case InteractionMode::DisturbWater:   return glm::vec4(0.20f, 0.82f, 1.00f, 0.95f);
        case InteractionMode::PlaceBoat:      return glm::vec4(0.25f, 0.95f, 0.45f, 0.95f);
        case InteractionMode::ObstaclePlace:  return glm::vec4(1.00f, 0.70f, 0.20f, 0.95f);
        case InteractionMode::ObstacleMove:   return glm::vec4(0.20f, 0.92f, 0.85f, 0.95f);
        case InteractionMode::ObstacleRotate: return glm::vec4(0.85f, 0.40f, 1.00f, 0.95f);
        case InteractionMode::ObstacleScale:  return glm::vec4(0.75f, 1.00f, 0.25f, 0.95f);
        case InteractionMode::ObstacleDelete: return glm::vec4(1.00f, 0.25f, 0.25f, 0.95f);
        }
        return glm::vec4(0.20f, 0.82f, 1.00f, 0.95f);
    };

    auto makePreviewBlock = [&]() {
        ObstacleBlock preview;
        float px = hoverWorldPos.x;
        float pz = hoverWorldPos.z;
        if (interaction.snapToGrid && interaction.gridSnapSize > 1e-4f) {
            px = std::round(px / interaction.gridSnapSize) * interaction.gridSnapSize;
            pz = std::round(pz / interaction.gridSnapSize) * interaction.gridSnapSize;
        }
        preview.position = glm::vec3(px, interaction.newBlockHeightY, pz);
        preview.scale    = interaction.newBlockSize;
        preview.rotation = glm::vec3(0.0f, interaction.newBlockYaw, 0.0f);
        preview.color    = interaction.newBlockColor;
        preview.enabled  = true;
        return preview;
    };

    const bool showObstaclePreview =
        (interaction.mode == InteractionMode::ObstaclePlace) &&
        isHoveringWater && !isManipulatingObstacle && !ui.wantCaptureMouse();

    if (sceneMode == WaterSceneMode::LocalPool) {
        // 1. Render 3D Rotated & Sized Obstacle Blocks & Boat (OPAQUE FIRST!)
        renderer.renderObstacles(obstacles.getBlocks(), obstacles.getSelectedBlockIndex());
        if (showObstaclePreview) {
            renderer.renderObstaclePreview(makePreviewBlock());
        }
        renderer.renderBoat(boat);

        // 2. Render Water Surface (TRANSLUCENT SECOND!)
        renderer.renderWater(waterMesh, timer.getTotalTime());

        // 3. Render Polished Surface Cursor
        if (isHoveringWater && interaction.showCursor && !ui.wantCaptureMouse()) {
            renderer.renderCursor(hoverWorldPos, interaction.brushRadius,
                                  getCursorColor(interaction.mode), isDisturbing || isManipulatingObstacle);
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
        if (showObstaclePreview) {
            renderer.renderObstaclePreview(makePreviewBlock());
        }
        renderer.renderBoat(boat);

        // 3. Infinite tessellated ocean surface (with overlaid local wave distortion when enabled)
        renderer.renderOcean(oceanParams, oceanTime, simulation.getGridCenter(), halfW, halfH);

        // 4. Floating surface cursor in hybrid / boat-placement / obstacle mode
        if ((showLocal || interaction.mode == InteractionMode::PlaceBoat || interaction.isObstacleMode()) &&
            isHoveringWater && interaction.showCursor && !ui.wantCaptureMouse()) {
            renderer.renderCursor(hoverWorldPos, interaction.brushRadius,
                                  getCursorColor(interaction.mode), isDisturbing || isManipulatingObstacle);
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
