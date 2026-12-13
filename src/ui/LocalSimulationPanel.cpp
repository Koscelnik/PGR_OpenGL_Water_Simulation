#include "ui/LocalSimulationPanel.h"
#include "simulation/WaterSimulation.h"
#include "simulation/WaterMesh.h"
#include "simulation/ObstacleManager.h"
#include <imgui.h>

void LocalSimulationPanel::render() {
    if (sceneMode == WaterSceneMode::InfiniteOcean) {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f),
                           "Local Simulation is inactive in Infinite Ocean mode.");
        if (ImGui::Button("Switch to Hybrid Ocean")) {
            sceneMode = WaterSceneMode::HybridOcean;
        }
        ImGui::SameLine();
        if (ImGui::Button("Switch to Local Water")) {
            sceneMode = WaterSceneMode::LocalPool;
        }
        ImGui::Separator();
    }

    // ── 1. Simulation Method & Parameters ──
    ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.5f, 1.0f), "2D Wave Equation Solver:");
    int methodCount = sim.getMethodCount();
    if (methodCount > 1) {
        int curMethod = sim.getCurrentMethodIndex();
        for (int i = 0; i < methodCount; ++i) {
            if (ImGui::RadioButton(sim.getMethodName(i), curMethod == i)) {
                sim.setMethod(i);
            }
        }
    } else if (methodCount == 1) {
        ImGui::TextDisabled("Active: %s", sim.getMethodName(0));
    } else {
        ImGui::TextDisabled("No simulation methods registered.");
    }

    sim.renderUI();

    if (ImGui::Button("Reset Water Heights")) {
        auto* method = sim.getCurrentMethod();
        if (method) method->reset();
    }

    // ── 2. Hybrid Ocean Overlay Coupling ──
    if (sceneMode == WaterSceneMode::HybridOcean) {
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.35f, 0.85f, 1.0f, 1.0f), "Hybrid Ocean Overlay:");
        ImGui::SliderFloat("Ripple Height Scale", &oceanParams.localRippleScale, 0.2f, 4.0f, "%.2fx");
        ImGui::SliderFloat("Horizontal Distortion", &oceanParams.localDistortion, 0.0f, 2.5f, "%.2f");
        glm::vec2 lc = sim.getGridCenter();
        ImGui::TextDisabled("Local Zone Center: (%.1f, %.1f) m (follows boat/camera)", lc.x, lc.y);
    }

    // ── 3. Water Grid Resolution ──
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.75f, 0.85f, 1.0f, 1.0f), "Water Grid Resolution:");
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
}
