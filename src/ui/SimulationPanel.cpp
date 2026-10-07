#include "ui/SimulationPanel.h"
#include "simulation/WaterSimulation.h"
#include "simulation/WaterMesh.h"
#include "simulation/ObstacleManager.h"
#include "renderer/Renderer.h"
#include <imgui.h>
#include <string>

void SimulationPanel::render() {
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

    if (interaction.mode == InteractionMode::DisturbWater) {
        ImGui::SliderFloat("Brush Radius", &interaction.brushRadius, 0.4f, 6.0f, "%.1f m");
        ImGui::SliderFloat("Impulse Strength", &interaction.disturbanceStrength, 0.5f, 8.0f, "%.1f");
        ImGui::TextDisabled("Action: LMB + drag creates smooth wave ripples.");
    } else {
        ImGui::TextDisabled("Action: LMB click on water surface to spawn block.");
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

    // ── 5. Visual Rendering Options ──
    ImGui::Text("Water Appearance:");
    ImGui::ColorEdit3("Water Color", &renderer.waterColor.r);
    ImGui::SliderFloat("Specular Power", &renderer.specularPower, 8.0f, 256.0f, "%.0f");
    ImGui::Checkbox("Wireframe Mode", &renderer.wireframe);
}
