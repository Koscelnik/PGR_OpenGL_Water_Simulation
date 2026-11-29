#include "ui/SimulationPanel.h"
#include "simulation/WaterSimulation.h"
#include "simulation/WaterMesh.h"
#include "simulation/ObstacleManager.h"
#include "simulation/BoatController.h"
#include "renderer/Renderer.h"
#include "renderer/Camera.h"
#include <imgui.h>
#include <string>

void SimulationPanel::render() {
    // ── 0. Water Scene Mode Selector (3 Modes) ──
    ImGui::TextColored(ImVec4(0.35f, 0.90f, 1.0f, 1.0f), "Water Mode:");
    int sm = static_cast<int>(sceneMode);
    if (ImGui::RadioButton("1. Local Water (2D Wave Eq)", sm == 0)) {
        sceneMode = WaterSceneMode::LocalPool;
    }
    if (ImGui::RadioButton("2. Infinite Ocean (Big Waves + LOD)", sm == 1)) {
        sceneMode = WaterSceneMode::InfiniteOcean;
    }
    if (ImGui::RadioButton("3. Hybrid Ocean (Big Waves + Local Distortion)", sm == 2)) {
        sceneMode = WaterSceneMode::HybridOcean;
    }
    ImGui::Separator();

    renderBoatControls();
    ImGui::Separator();

    if (sceneMode == WaterSceneMode::LocalPool) {
        renderLocalWaterControls();
    } else {
        renderInfiniteOceanControls();
    }
}

void SimulationPanel::renderBoatControls() {
    if (ImGui::CollapsingHeader("Controllable Boat (Third-Person Drive)", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Button("Spawn & Drive Boat")) {
            glm::vec3 tgt = camera.getTarget();
            glm::vec3 spawnPos = (sceneMode == WaterSceneMode::LocalPool)
                                     ? glm::vec3(0.0f)
                                     : glm::vec3(tgt.x, 0.0f, tgt.z);
            for (int tries = 0; tries < 12; ++tries) {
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
            float initialYaw = camera.getYaw() + 180.0f;
            boat.spawn(spawnPos, initialYaw);
        }
        if (boat.isActive()) {
            ImGui::SameLine();
            if (ImGui::Button("Remove Boat")) {
                boat.despawn();
            }
            ImGui::SameLine();
            if (ImGui::Button("Recenter View")) {
                boat.cameraOrbitYawOffset = 0.0f;
                boat.cameraPitch = 20.0f;
                boat.cameraDistance = 18.0f;
                boat.setThirdPersonCamera(true);
            }
        }

        if (boat.isActive()) {
            bool tp = boat.isThirdPersonCamera();
            if (ImGui::Checkbox("Third-Person Camera (C)", &tp)) {
                boat.setThirdPersonCamera(tp);
            }
            ImGui::Text("Speed: %.1f m/s | Heading: %.0f deg | Pitch: %.1f | Roll: %.1f",
                        boat.getSpeed(), boat.getYaw(), boat.getPitch(), boat.getRoll());
            ImGui::TextDisabled("W/S: Throttle | A/D: Steer | Shift: Boost | RMB: Look | Scroll: Zoom | C: Free Cam");
            ImGui::SliderFloat("Boat Max Speed", &boat.maxSpeed, 4.0f, 35.0f, "%.1f m/s");
            ImGui::SliderFloat("Boat Turn Rate", &boat.turnRateDeg, 20.0f, 120.0f, "%.0f deg/s");
            ImGui::Checkbox("Generate Boat Local Waves", &boat.enableWake);
            if (boat.enableWake) {
                ImGui::SliderFloat("Boat Wake Strength", &boat.wakeStrength, 0.5f, 10.0f, "%.2f");
                ImGui::SliderFloat("Boat Wake Radius", &boat.wakeRadius, 0.6f, 4.0f, "%.2f m");
            }
            ImGui::ColorEdit3("Boat Hull Color", &boat.hullColor.r);
        } else {
            ImGui::TextDisabled("Click 'Spawn & Drive Boat' or select 'Place Boat' and click water.");
        }
    }
}

void SimulationPanel::renderInfiniteOceanControls() {
    const bool isHybrid = (sceneMode == WaterSceneMode::HybridOcean);

    // ── 1. Sea State Presets & Camera ──
    ImGui::TextColored(ImVec4(0.3f, 0.85f, 1.0f, 1.0f), "Sea State Presets:");
    if (ImGui::Button("Calm"))     oceanParams.applyPreset(OceanPreset::Calm);
    ImGui::SameLine();
    if (ImGui::Button("Moderate")) oceanParams.applyPreset(OceanPreset::Moderate);
    ImGui::SameLine();
    if (ImGui::Button("Rough"))    oceanParams.applyPreset(OceanPreset::Rough);
    ImGui::SameLine();
    if (ImGui::Button("Storm"))    oceanParams.applyPreset(OceanPreset::Storm);

    ImGui::Checkbox("Pause Waves", &oceanParams.paused);
    ImGui::SameLine();
    if (ImGui::Button("Reset Camera")) {
        if (isHybrid) {
            camera.init(38.0f, 28.0f, 35.0f, glm::vec3(0.0f));
        } else {
            camera.init(65.0f, 18.0f, 35.0f, glm::vec3(0.0f));
        }
    }
    if (isHybrid) {
        ImGui::TextDisabled("LMB drag: Disturb close waves | WASD: Sail | RMB: Orbit | Scroll: Zoom");
    } else {
        ImGui::TextDisabled("WASD / Arrows: Sail | Shift: Fast | RMB: Orbit | MMB: Pan | Scroll: Zoom");
    }

    ImGui::Separator();

    // ── 1B. Close Local Wave Distortion Overlay (Mode 3) ──
    if (isHybrid && ImGui::CollapsingHeader("Close Local Wave Distortion (Overlay)", ImGuiTreeNodeFlags_DefaultOpen)) {
        oceanParams.blendLocalWater = true;

        int mode = static_cast<int>(interaction.mode);
        if (ImGui::RadioButton("Disturb Waves##hyb", mode == 0)) {
            interaction.mode = InteractionMode::DisturbWater;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Place 3D Block##hyb", mode == 1)) {
            interaction.mode = InteractionMode::PlaceBlock;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Place Boat##hyb", mode == 2)) {
            interaction.mode = InteractionMode::PlaceBoat;
        }

        if (interaction.mode == InteractionMode::DisturbWater) {
            ImGui::SliderFloat("Brush Radius##hyb", &interaction.brushRadius, 0.4f, 6.0f, "%.1f m");
            ImGui::SliderFloat("Impulse Strength##hyb", &interaction.disturbanceStrength, 0.5f, 8.0f, "%.1f");
        } else if (interaction.mode == InteractionMode::PlaceBoat) {
            ImGui::TextDisabled("Action: LMB click on ocean to place boat & snap to 3rd person.");
        }
        ImGui::Checkbox("Show Cursor on Waves##hyb", &interaction.showCursor);

        ImGui::SliderFloat("Local Ripple Height Scale", &oceanParams.localRippleScale, 0.2f, 4.0f, "%.2fx");
        ImGui::SliderFloat("Local Horizontal Distortion", &oceanParams.localDistortion, 0.0f, 2.5f, "%.2f");
        sim.renderUI();

        if (ImGui::Button("Reset Local Ripples##hyb")) {
            auto* method = sim.getCurrentMethod();
            if (method) method->reset();
        }
        ImGui::SameLine();
        if (ImGui::Button("Angled Jetty##hyb")) obstacles.createAngledJettyPreset();
        ImGui::SameLine();
        if (ImGui::Button("Island##hyb")) obstacles.createIslandPreset();
        ImGui::SameLine();
        if (ImGui::Button("Clear Blocks##hyb")) obstacles.clear();

        glm::vec2 lc = sim.getGridCenter();
        ImGui::TextDisabled("Local Zone Center: (%.1f, %.1f) m (follows camera)", lc.x, lc.y);
    }

    // ── 2. Fragment Shaders: Fake Micro-Ripples & Sharp-Wave White Foam ──
    if (ImGui::CollapsingHeader("Fragment Shaders (Micro-Ripples & Sharp Foam)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("1. Fake Small Micro-Ripples", &oceanParams.enableMicroRipples);
        if (oceanParams.enableMicroRipples) {
            ImGui::SliderFloat("Micro-Ripple Strength", &oceanParams.detailNormalStrength, 0.0f, 0.9f, "%.2f");
            ImGui::SliderFloat("Micro-Ripple Frequency", &oceanParams.microRippleFreq, 0.3f, 3.0f, "%.2fx");
        }
        ImGui::Checkbox("2. Sharp-Wave Local White Foam", &oceanParams.enableLocalSharpFoam);
        if (oceanParams.enableLocalSharpFoam) {
            ImGui::SliderFloat("Local Foam Threshold", &oceanParams.localFoamThreshold, 0.05f, 1.0f, "%.2f");
            ImGui::SliderFloat("Local Foam Intensity", &oceanParams.localFoamIntensity, 0.0f, 2.5f, "%.2f");
        }
        ImGui::SliderFloat("Big-Wave Foam Threshold", &oceanParams.foamThreshold, 0.05f, 0.85f, "%.2f");
        ImGui::SliderFloat("Big-Wave Foam Intensity", &oceanParams.foamIntensity, 0.0f, 2.0f, "%.2f");
    }

    // ── 3. Big Waves (Gerstner Spectrum) ──
    if (ImGui::CollapsingHeader("Big Waves (Gerstner Spectrum)", ImGuiTreeNodeFlags_DefaultOpen)) {
        bool dirty = false;
        dirty |= ImGui::SliderInt("Wave Count", &oceanParams.waveCount, 1, OceanParams::MAX_WAVES);
        dirty |= ImGui::SliderFloat("Wave Height", &oceanParams.waveHeight, 0.1f, 8.0f, "%.2f m");
        dirty |= ImGui::SliderFloat("Steepness", &oceanParams.steepness, 0.0f, 0.85f, "%.2f");
        dirty |= ImGui::SliderFloat("Wind Direction", &oceanParams.windDirectionDeg, -180.0f, 180.0f, "%.0f deg");
        dirty |= ImGui::SliderFloat("Wind Spread", &oceanParams.windSpreadDeg, 0.0f, 90.0f, "%.0f deg");
        dirty |= ImGui::SliderFloat("Min Wavelength", &oceanParams.minWavelength, 2.0f, 40.0f, "%.1f m");
        dirty |= ImGui::SliderFloat("Max Wavelength", &oceanParams.maxWavelength, 40.0f, 350.0f, "%.0f m");
        ImGui::SliderFloat("Time Scale", &oceanParams.timeScale, 0.1f, 3.0f, "%.2fx");

        if (dirty) {
            oceanParams.regenerateWaves();
        }
    }

    // ── 4. GPU Tessellation & Distance LOD ──
    if (ImGui::CollapsingHeader("GPU Tessellation & Distance LOD")) {
        const auto& oceanRenderer = renderer.getOceanRenderer();
        const auto& oMesh = oceanRenderer.getMesh();
        float maxHwTess = static_cast<float>(oceanRenderer.getMaxHardwareTessLevel());

        ImGui::Checkbox("Adaptive Distance LOD", &oceanParams.enableAdaptiveLOD);
        ImGui::Checkbox("Frustum Culling (TCS)", &oceanParams.enableFrustumCulling);
        ImGui::Checkbox("Wireframe Mode", &renderer.wireframe);

        if (oceanParams.enableAdaptiveLOD) {
            ImGui::SliderFloat("LOD Detail Scale", &oceanParams.lodScale, 8.0f, 120.0f, "%.1f");
            ImGui::SliderFloat("Max Tess Level", &oceanParams.maxTessLevel, 2.0f, maxHwTess, "%.0f");
            ImGui::SliderFloat("Distance Falloff", &oceanParams.lodDistanceExponent, 0.0f, 0.6f, "%.2f");
        } else {
            ImGui::SliderFloat("Fixed Tess Level", &oceanParams.fixedTessLevel, 1.0f, maxHwTess, "%.0f");
        }

        const char* debugItems[] = {
            "Shaded Ocean",
            "LOD Rings",
            "Tessellation Heatmap",
            "World Normals"
        };
        int dbg = static_cast<int>(oceanParams.debugView);
        if (ImGui::Combo("Debug View", &dbg, debugItems, 4)) {
            oceanParams.debugView = static_cast<OceanDebugView>(dbg);
        }

        glm::vec3 camPos = camera.getPosition();
        ImGui::TextDisabled("Rings: %d | Patches: %d | Coverage: +/-%.0f m | Max HW Tess: %.0f",
                            oMesh.getRingCount(), oMesh.getPatchCount(),
                            oMesh.getCoverageRadius(), maxHwTess);
        ImGui::TextDisabled("Camera XZ: (%.1f, %.1f) m | Height: %.1f m",
                            camPos.x, camPos.z, camPos.y);
    }

    // ── 5. Ocean Shading & Sky ──
    if (ImGui::CollapsingHeader("Ocean Shading & Sky")) {
        ImGui::ColorEdit3("Deep Color", &oceanParams.deepColor.r);
        ImGui::ColorEdit3("Shallow Color", &oceanParams.shallowColor.r);
        ImGui::ColorEdit3("Subsurface Scatter", &oceanParams.sssColor.r);
        ImGui::ColorEdit3("Foam Color", &oceanParams.foamColor.r);
        ImGui::SliderFloat("Horizon Fog Dist", &oceanParams.fogDistance, 400.0f, 3200.0f, "%.0f m");
        ImGui::SliderFloat("Sun Elevation", &oceanParams.sunElevationDeg, 2.0f, 80.0f, "%.1f deg");
        ImGui::SliderFloat("Sun Azimuth", &oceanParams.sunAzimuthDeg, -180.0f, 180.0f, "%.0f deg");
        ImGui::ColorEdit3("Sky Zenith", &oceanParams.skyZenithColor.r);
        ImGui::ColorEdit3("Sky Horizon", &oceanParams.skyHorizonColor.r);
    }
}

void SimulationPanel::renderLocalWaterControls() {
    // ── 1. Mouse Interaction Tool ──
    ImGui::TextColored(ImVec4(0.3f, 0.85f, 1.0f, 1.0f), "Mouse Left-Click Tool:");

    int mode = static_cast<int>(interaction.mode);
    if (ImGui::RadioButton("Disturb Water (Waves)", mode == 0)) {
        interaction.mode = InteractionMode::DisturbWater;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Place 3D Block", mode == 1)) {
        interaction.mode = InteractionMode::PlaceBlock;
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Place Boat", mode == 2)) {
        interaction.mode = InteractionMode::PlaceBoat;
    }

    if (interaction.mode == InteractionMode::DisturbWater) {
        ImGui::SliderFloat("Brush Radius", &interaction.brushRadius, 0.4f, 6.0f, "%.1f m");
        ImGui::SliderFloat("Impulse Strength", &interaction.disturbanceStrength, 0.5f, 8.0f, "%.1f");
        ImGui::TextDisabled("Action: LMB + drag creates smooth wave ripples.");
    } else if (interaction.mode == InteractionMode::PlaceBlock) {
        ImGui::TextDisabled("Action: LMB click on water surface to spawn block.");
    } else {
        ImGui::TextDisabled("Action: LMB click on water surface to place boat & snap to 3rd person.");
    }
    ImGui::Checkbox("Show Cursor on Water", &interaction.showCursor);

    ImGui::Separator();

    // ── 2. 3D Obstacle Blocks (Placement, Sizing, 3D Rotation) ──
    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "3D Obstacle Blocks (Rotatable & Scalable):");

    if (ImGui::Button("+ Add Block")) {
        obstacles.addBlock(glm::vec3(0.0f, 0.6f, 0.0f), glm::vec3(6.0f, 1.8f, 2.5f), glm::vec3(0.0f));
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear All Blocks")) {
        obstacles.clear();
    }

    // Presets
    ImGui::Text("Presets:");
    ImGui::SameLine();
    if (ImGui::Button("Angled Jetty")) {
        obstacles.createAngledJettyPreset();
    }
    ImGui::SameLine();
    if (ImGui::Button("Harbor")) {
        obstacles.createHarborPreset();
    }
    ImGui::SameLine();
    if (ImGui::Button("Island")) {
        obstacles.createIslandPreset();
    }

    int blockCount = obstacles.getBlockCount();
    ImGui::Text("Active Blocks: %d", blockCount);

    if (blockCount > 0) {
        int selectedIdx = obstacles.getSelectedBlockIndex();
        if (selectedIdx < 0 || selectedIdx >= blockCount) {
            selectedIdx = 0;
            obstacles.setSelectedBlockIndex(0);
        }

        auto& blocks = obstacles.getBlocks();
        std::string previewName = blocks[selectedIdx].name;

        if (ImGui::BeginCombo("Select Block", previewName.c_str())) {
            for (int i = 0; i < blockCount; ++i) {
                bool isSelected = (i == selectedIdx);
                if (ImGui::Selectable(blocks[i].name.c_str(), isSelected)) {
                    obstacles.setSelectedBlockIndex(i);
                }
                if (isSelected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        ObstacleBlock* curBlock = obstacles.getSelectedBlock();
        if (curBlock) {
            ImGui::PushID(curBlock->id);

            bool changed = false;

            // Block dimensions (size in all dimensions)
            ImGui::Text("Dimensions & Transform:");
            if (ImGui::DragFloat3("Size (X, Y, Z)", &curBlock->scale.x, 0.1f, 0.2f, 40.0f, "%.2f m")) {
                changed = true;
            }

            // Block rotation in all dimensions
            if (ImGui::DragFloat3("Rotation (X, Y, Z)", &curBlock->rotation.x, 1.0f, -180.0f, 180.0f, "%.1f deg")) {
                changed = true;
            }

            // Block position in 3D space
            if (ImGui::DragFloat3("Position (X, Y, Z)", &curBlock->position.x, 0.1f, -40.0f, 40.0f, "%.2f m")) {
                changed = true;
            }

            // Color
            ImGui::ColorEdit3("Block Color", &curBlock->color.r);

            if (changed) {
                obstacles.markDirty();
            }

            if (ImGui::Button("Duplicate Block")) {
                obstacles.duplicateBlock(selectedIdx);
            }
            ImGui::SameLine();
            if (ImGui::Button("Delete Block")) {
                obstacles.removeBlock(selectedIdx);
            }

            ImGui::PopID();
        }
    }

    ImGui::Separator();

    // ── 3. Simulation Method & Parameters ──
    ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.5f, 1.0f), "Simulation Method:");
    int methodCount = sim.getMethodCount();
    if (methodCount > 1) {
        int curMethod = sim.getCurrentMethodIndex();
        for (int i = 0; i < methodCount; ++i) {
            if (ImGui::RadioButton(sim.getMethodName(i), curMethod == i)) {
                sim.setMethod(i);
            }
        }
    } else if (methodCount == 1) {
        ImGui::Text("Active: %s", sim.getMethodName(0));
    } else {
        ImGui::TextDisabled("No simulation methods registered.");
    }

    sim.renderUI();

    if (ImGui::Button("Reset Water Heights")) {
        auto* method = sim.getCurrentMethod();
        if (method) method->reset();
    }

    ImGui::Separator();

    // ── 4. Water Grid Resolution ──
    ImGui::Text("Water Mesh Resolution:");
    ImGui::SliderInt("Grid Width",  &newGridW, 16, 512);
    ImGui::SliderInt("Grid Height", &newGridH, 16, 512);
    ImGui::SliderFloat("Grid Spacing", &newSpacing, 0.1f, 2.0f, "%.2f m");

    if (ImGui::Button("Apply Resolution")) {
        sim.resize(newGridW, newGridH, newSpacing);
        mesh.destroy();
        mesh.init(newGridW, newGridH, newSpacing);
        obstacles.markDirty();
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(%d verts, %d tris)", mesh.getVertexCount(), mesh.getTriangleCount());

    ImGui::Separator();

    // ── 5. Visual Rendering & Fragment Shaders ──
    ImGui::Text("Water Appearance & Fragment Shaders:");
    const char* localShaderItems[] = {
        "Basic Blinn-Phong (water.frag)",
        "1: Fake Small Ripples (water_ripples.frag)",
        "2: Sharp-Wave White Foam (water_foam.frag)",
        "3: Ripples + Sharp Foam (water_detailed_foam.frag)"
    };
    int lsm = static_cast<int>(renderer.localShaderMode);
    if (ImGui::Combo("Fragment Shader", &lsm, localShaderItems, 4)) {
        renderer.localShaderMode = static_cast<LocalWaterShaderMode>(lsm);
    }

    if (renderer.localShaderMode == LocalWaterShaderMode::MicroRipples ||
        renderer.localShaderMode == LocalWaterShaderMode::Combined) {
        ImGui::SliderFloat("Fake Ripple Strength", &renderer.localMicroRippleStrength, 0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat("Fake Ripple Scale", &renderer.localMicroRippleScale, 0.4f, 4.0f, "%.2f");
    }
    if (renderer.localShaderMode == LocalWaterShaderMode::SharpWaveFoam ||
        renderer.localShaderMode == LocalWaterShaderMode::Combined) {
        ImGui::SliderFloat("Sharp Foam Threshold", &renderer.localFoamThreshold, 0.05f, 1.2f, "%.2f");
        ImGui::SliderFloat("Sharp Foam Intensity", &renderer.localFoamIntensity, 0.0f, 2.5f, "%.2f");
        ImGui::ColorEdit3("Foam Color##local", &renderer.localFoamColor.r);
    }

    ImGui::ColorEdit3("Water Color", &renderer.waterColor.r);
    ImGui::SliderFloat("Specular Power", &renderer.specularPower, 8.0f, 256.0f, "%.0f");
    ImGui::Checkbox("Wireframe Mode", &renderer.wireframe);
}
