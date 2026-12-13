#include "ui/GlobalSimulationPanel.h"
#include "renderer/Camera.h"
#include <imgui.h>

void GlobalSimulationPanel::render() {
    if (sceneMode == WaterSceneMode::LocalPool) {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.3f, 1.0f),
                           "Global Gerstner Ocean is inactive in Local Water mode.");
        if (ImGui::Button("Switch to Hybrid Ocean")) {
            sceneMode = WaterSceneMode::HybridOcean;
        }
        ImGui::SameLine();
        if (ImGui::Button("Switch to Infinite Ocean")) {
            sceneMode = WaterSceneMode::InfiniteOcean;
        }
        ImGui::Separator();
    }

    ImGui::Checkbox("Pause Waves", &oceanParams.paused);
    ImGui::SameLine();
    if (ImGui::Button("Reset Camera")) {
        if (sceneMode == WaterSceneMode::HybridOcean) {
            camera.init(38.0f, 28.0f, 35.0f, glm::vec3(0.0f));
        } else {
            camera.init(65.0f, 18.0f, 35.0f, glm::vec3(0.0f));
        }
    }
    ImGui::SliderFloat("Time Scale", &oceanParams.timeScale, 0.1f, 3.0f, "%.2fx");

    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.35f, 0.85f, 1.0f, 1.0f), "Gerstner Wave Spectrum:");
    bool dirty = false;
    dirty |= ImGui::SliderInt("Wave Count", &oceanParams.waveCount, 1, OceanParams::MAX_WAVES);
    dirty |= ImGui::SliderFloat("Wave Height", &oceanParams.waveHeight, 0.1f, 8.0f, "%.2f m");
    dirty |= ImGui::SliderFloat("Steepness", &oceanParams.steepness, 0.0f, 0.85f, "%.2f");
    dirty |= ImGui::SliderFloat("Wind Direction", &oceanParams.windDirectionDeg, -180.0f, 180.0f, "%.0f deg");
    dirty |= ImGui::SliderFloat("Wind Spread", &oceanParams.windSpreadDeg, 0.0f, 90.0f, "%.0f deg");
    dirty |= ImGui::SliderFloat("Min Wavelength", &oceanParams.minWavelength, 2.0f, 40.0f, "%.1f m");
    dirty |= ImGui::SliderFloat("Max Wavelength", &oceanParams.maxWavelength, 40.0f, 350.0f, "%.0f m");

    if (ImGui::InputInt("Seed", &oceanParams.seed)) {
        dirty = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Randomize")) {
        oceanParams.seed += 7919;
        dirty = true;
    }

    if (dirty) {
        oceanParams.regenerateWaves();
    }

    ImGui::Separator();
    ImGui::TextDisabled("WASD/Arrows: Sail | Shift: Fast | RMB: Orbit | MMB: Pan | Scroll: Zoom");
}
