#include "ui/ObstaclesPanel.h"
#include "simulation/ObstacleManager.h"
#include "renderer/Camera.h"
#include <imgui.h>
#include <string>

void ObstaclesPanel::render() {
    if (sceneMode == WaterSceneMode::InfiniteOcean) {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f),
                           "Obstacles interact with water in Local & Hybrid modes.");
    }

    // ── 1. Cursor Modes ──
    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "Cursor Tool Mode:");

    auto modeBtn = [&](const char* label, InteractionMode m, const ImVec4& activeCol) {
        bool active = (interaction.mode == m);
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button, activeCol);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(activeCol.x + 0.1f, activeCol.y + 0.1f, activeCol.z + 0.1f, 1.0f));
        }
        if (ImGui::Button(label)) {
            interaction.mode = m;
        }
        if (active) {
            ImGui::PopStyleColor(2);
        }
    };

    modeBtn("Place",  InteractionMode::ObstaclePlace,  ImVec4(0.78f, 0.45f, 0.10f, 1.0f));
    ImGui::SameLine();
    modeBtn("Move",   InteractionMode::ObstacleMove,   ImVec4(0.10f, 0.58f, 0.56f, 1.0f));
    ImGui::SameLine();
    modeBtn("Rotate", InteractionMode::ObstacleRotate, ImVec4(0.55f, 0.22f, 0.78f, 1.0f));
    ImGui::SameLine();
    modeBtn("Scale",  InteractionMode::ObstacleScale,  ImVec4(0.45f, 0.65f, 0.12f, 1.0f));
    ImGui::SameLine();
    modeBtn("Delete", InteractionMode::ObstacleDelete, ImVec4(0.75f, 0.16f, 0.16f, 1.0f));

    if (interaction.mode == InteractionMode::ObstaclePlace) {
        ImGui::TextDisabled("LMB click: Place block | LMB drag: Place & size footprint | Q/E: Rotate yaw");
    } else if (interaction.mode == InteractionMode::ObstacleMove) {
        ImGui::TextDisabled("LMB drag block: Move X/Z | Shift+LMB drag: Move Y | Q/E: Yaw | Del: Delete");
    } else if (interaction.mode == InteractionMode::ObstacleRotate) {
        ImGui::TextDisabled("LMB drag block: Rotate Yaw | Shift+LMB drag: Pitch/Roll | Q/E: 15 deg | Del: Delete");
    } else if (interaction.mode == InteractionMode::ObstacleScale) {
        ImGui::TextDisabled("LMB drag block: Scale X/Z | Shift+LMB drag: Scale Y | Del: Delete");
    } else if (interaction.mode == InteractionMode::ObstacleDelete) {
        ImGui::TextDisabled("LMB click any block to delete it.");
    } else {
        ImGui::TextDisabled("Pick a tool above to place or edit obstacles directly in 3D.");
    }

    // ── 2. Snapping ──
    ImGui::Checkbox("Grid Snap", &interaction.snapToGrid);
    if (interaction.snapToGrid) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(100.0f);
        ImGui::DragFloat("##gridSnap", &interaction.gridSnapSize, 0.1f, 0.25f, 10.0f, "%.2f m");
    }
    ImGui::SameLine();
    ImGui::Checkbox("Angle Snap", &interaction.angleSnap);
    if (interaction.angleSnap) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(90.0f);
        ImGui::DragFloat("##angSnap", &interaction.angleSnapDeg, 1.0f, 5.0f, 90.0f, "%.0f deg");
    }

    // ── 3. Placement Defaults ──
    if (ImGui::CollapsingHeader("Placement Defaults",
                                interaction.mode == InteractionMode::ObstaclePlace
                                    ? ImGuiTreeNodeFlags_DefaultOpen
                                    : 0)) {
        ImGui::DragFloat3("Default Size", &interaction.newBlockSize.x, 0.1f, 0.4f, 40.0f, "%.2f m");
        ImGui::SliderFloat("Default Yaw", &interaction.newBlockYaw, -180.0f, 180.0f, "%.0f deg");
        ImGui::SliderFloat("Default Height Y", &interaction.newBlockHeightY, -3.0f, 6.0f, "%.2f m");
        ImGui::ColorEdit3("Default Color", &interaction.newBlockColor.r);
    }

    ImGui::Separator();

    // ── 4. Quick Actions & Presets ──
    if (ImGui::Button("+ Add at Center")) {
        obstacles.addBlock(glm::vec3(0.0f, interaction.newBlockHeightY, 0.0f),
                           interaction.newBlockSize,
                           glm::vec3(0.0f, interaction.newBlockYaw, 0.0f),
                           interaction.newBlockColor);
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear All")) {
        obstacles.clear();
    }

    ImGui::Text("Presets:");
    ImGui::SameLine();
    if (ImGui::Button("Angled Jetty")) obstacles.createAngledJettyPreset();
    ImGui::SameLine();
    if (ImGui::Button("Harbor")) obstacles.createHarborPreset();
    ImGui::SameLine();
    if (ImGui::Button("Island")) obstacles.createIslandPreset();

    ImGui::Separator();

    // ── 5. Block List & Inspector ──
    int blockCount = obstacles.getBlockCount();
    ImGui::Text("Active Blocks: %d", blockCount);

    if (blockCount > 0) {
        int selectedIdx = obstacles.getSelectedBlockIndex();
        if (selectedIdx < 0 || selectedIdx >= blockCount) {
            selectedIdx = 0;
            obstacles.setSelectedBlockIndex(0);
        }

        auto& blocks = obstacles.getBlocks();
        if (ImGui::BeginCombo("Selected Block", blocks[selectedIdx].name.c_str())) {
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

            if (ImGui::Checkbox("Enabled", &curBlock->enabled)) {
                changed = true;
            }
            ImGui::SameLine();
            if (ImGui::Button("Focus Camera")) {
                camera.setTarget(curBlock->position);
            }

            if (ImGui::DragFloat3("Position (X, Y, Z)", &curBlock->position.x, 0.1f, -60.0f, 60.0f, "%.2f m")) {
                changed = true;
            }
            if (ImGui::DragFloat3("Rotation (X, Y, Z)", &curBlock->rotation.x, 1.0f, -180.0f, 180.0f, "%.1f deg")) {
                changed = true;
            }
            if (ImGui::DragFloat3("Size (X, Y, Z)", &curBlock->scale.x, 0.1f, 0.3f, 40.0f, "%.2f m")) {
                changed = true;
            }
            ImGui::ColorEdit3("Color", &curBlock->color.r);

            if (changed) {
                obstacles.markDirty();
            }

            if (ImGui::Button("Duplicate")) {
                obstacles.duplicateBlock(selectedIdx);
            }
            ImGui::SameLine();
            if (ImGui::Button("Delete")) {
                obstacles.removeBlock(selectedIdx);
            }

            ImGui::PopID();
        }
    }
}
