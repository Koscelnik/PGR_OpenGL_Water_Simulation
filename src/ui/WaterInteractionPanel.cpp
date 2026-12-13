#include "ui/WaterInteractionPanel.h"
#include "simulation/BoatController.h"
#include "simulation/ObstacleManager.h"
#include "renderer/Camera.h"
#include <imgui.h>

void WaterInteractionPanel::render() {
    // ── 1. Point / Brush Interaction ──
    if (ImGui::CollapsingHeader("Point & Brush Interaction", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (interaction.isObstacleMode()) {
            ImGui::TextColored(ImVec4(1.0f, 0.72f, 0.25f, 1.0f),
                               "Obstacle cursor tool is active. Select a water tool below:");
        }

        auto toolButton = [&](const char* label, InteractionMode m, const ImVec4& col) {
            bool active = (interaction.mode == m);
            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, col);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(col.x + 0.1f, col.y + 0.1f, col.z + 0.1f, 1.0f));
            }
            if (ImGui::Button(label)) {
                interaction.mode = m;
            }
            if (active) {
                ImGui::PopStyleColor(2);
            }
        };

        toolButton("Disturb Water (Brush)", InteractionMode::DisturbWater, ImVec4(0.12f, 0.52f, 0.72f, 1.0f));
        ImGui::SameLine();
        toolButton("Place Boat (Click)", InteractionMode::PlaceBoat, ImVec4(0.14f, 0.58f, 0.30f, 1.0f));

        if (interaction.mode == InteractionMode::DisturbWater) {
            ImGui::SliderFloat("Brush Radius", &interaction.brushRadius, 0.4f, 6.0f, "%.1f m");
            ImGui::SliderFloat("Impulse Strength", &interaction.disturbanceStrength, 0.5f, 8.0f, "%.1f");
            ImGui::TextDisabled("LMB + drag on water creates continuous ripples.");
        } else if (interaction.mode == InteractionMode::PlaceBoat) {
            ImGui::TextDisabled("LMB click on water places the boat & enters 3rd-person view.");
        }

        ImGui::Checkbox("Show Cursor on Water", &interaction.showCursor);

        if (sceneMode == WaterSceneMode::InfiniteOcean && interaction.mode == InteractionMode::DisturbWater) {
            ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f),
                               "Tip: Switch to Hybrid or Local mode to see wave ripples.");
        }
    }

    // ── 2. Controllable Boat ──
    if (ImGui::CollapsingHeader("Controllable Boat (Third-Person)", ImGuiTreeNodeFlags_DefaultOpen)) {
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
            ImGui::TextDisabled("W/S: Throttle | A/D: Steer | Shift: Boost | RMB: Look | Scroll: Zoom | C: Cam");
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
