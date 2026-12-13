#include "ui/TessellationPanel.h"
#include "renderer/Renderer.h"
#include "renderer/Camera.h"
#include <imgui.h>
#include <algorithm>

void TessellationPanel::render() {
    if (sceneMode == WaterSceneMode::LocalPool) {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f),
                           "GPU Tessellation is used in Ocean & Hybrid modes.");
        if (ImGui::Button("Switch to Hybrid Ocean")) {
            sceneMode = WaterSceneMode::HybridOcean;
        }
        ImGui::SameLine();
        if (ImGui::Button("Switch to Infinite Ocean")) {
            sceneMode = WaterSceneMode::InfiniteOcean;
        }
        ImGui::Separator();
    }

    const auto& oceanRenderer = renderer.getOceanRenderer();
    const auto& oMesh = oceanRenderer.getMesh();
    float maxHwTess = static_cast<float>(oceanRenderer.getMaxHardwareTessLevel());

    ImGui::Checkbox("Adaptive Distance LOD", &oceanParams.enableAdaptiveLOD);
    ImGui::Checkbox("Frustum Culling (TCS)", &oceanParams.enableFrustumCulling);

    if (oceanParams.enableAdaptiveLOD) {
        ImGui::SliderFloat("LOD Detail Scale", &oceanParams.lodScale, 8.0f, 120.0f, "%.1f");
        ImGui::SliderFloat("Max Tess Level", &oceanParams.maxTessLevel, 2.0f, maxHwTess, "%.0f");
        ImGui::SliderFloat("Distance Falloff", &oceanParams.lodDistanceExponent, 0.0f, 0.6f, "%.2f");
    } else {
        ImGui::SliderFloat("Fixed Tess Level", &oceanParams.fixedTessLevel, 1.0f, maxHwTess, "%.0f");
    }

    ImGui::Separator();
    ImGui::Text("Quality Presets:");
    if (ImGui::Button("Low")) {
        oceanParams.enableAdaptiveLOD = true;
        oceanParams.lodScale = 18.0f;
        oceanParams.maxTessLevel = std::min(16.0f, maxHwTess);
        oceanParams.lodDistanceExponent = 0.30f;
    }
    ImGui::SameLine();
    if (ImGui::Button("Medium")) {
        oceanParams.enableAdaptiveLOD = true;
        oceanParams.lodScale = 32.0f;
        oceanParams.maxTessLevel = std::min(32.0f, maxHwTess);
        oceanParams.lodDistanceExponent = 0.24f;
    }
    ImGui::SameLine();
    if (ImGui::Button("High")) {
        oceanParams.enableAdaptiveLOD = true;
        oceanParams.lodScale = 44.0f;
        oceanParams.maxTessLevel = maxHwTess;
        oceanParams.lodDistanceExponent = 0.20f;
    }
    ImGui::SameLine();
    if (ImGui::Button("Ultra")) {
        oceanParams.enableAdaptiveLOD = true;
        oceanParams.lodScale = 80.0f;
        oceanParams.maxTessLevel = maxHwTess;
        oceanParams.lodDistanceExponent = 0.12f;
    }

    ImGui::Separator();
    glm::vec3 camPos = camera.getPosition();
    ImGui::TextDisabled("Rings: %d | Patches: %d | Coverage: +/-%.0f m",
                        oMesh.getRingCount(), oMesh.getPatchCount(), oMesh.getCoverageRadius());
    ImGui::TextDisabled("Max HW Tess: %.0f | Cam XZ: (%.1f, %.1f) m | Y: %.1f m",
                        maxHwTess, camPos.x, camPos.z, camPos.y);
}
