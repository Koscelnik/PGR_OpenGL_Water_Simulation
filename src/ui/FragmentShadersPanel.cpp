#include "ui/FragmentShadersPanel.h"
#include "renderer/Renderer.h"
#include <imgui.h>

void FragmentShadersPanel::render() {
    // ── 1. Ocean / Hybrid Fragment Shaders ──
    if (ImGui::CollapsingHeader("Ocean & Hybrid Shaders", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (sceneMode == WaterSceneMode::LocalPool) {
            ImGui::TextDisabled("(Applies in Infinite Ocean / Hybrid modes)");
        }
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

    // ── 2. Local Water Fragment Shaders ──
    if (ImGui::CollapsingHeader("Local Water Shaders", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (sceneMode != WaterSceneMode::LocalPool) {
            ImGui::TextDisabled("(Applies in Local Water mode)");
        }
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
        }

        ImGui::Separator();
        ImGui::SliderFloat("Ambient Strength", &renderer.ambientStrength, 0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat("Specular Power", &renderer.specularPower, 8.0f, 256.0f, "%.0f");
    }
}
