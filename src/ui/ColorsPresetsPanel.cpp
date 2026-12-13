#include "ui/ColorsPresetsPanel.h"
#include "renderer/Renderer.h"
#include <imgui.h>

void ColorsPresetsPanel::render() {
    // ── 1. Sea State Presets ──
    if (ImGui::CollapsingHeader("Sea State Presets", ImGuiTreeNodeFlags_DefaultOpen)) {
        auto presetBtn = [&](const char* label, OceanPreset p) {
            bool active = (oceanParams.activePreset == p);
            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.50f, 0.72f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.60f, 0.85f, 1.0f));
            }
            if (ImGui::Button(label)) {
                oceanParams.applyPreset(p);
            }
            if (active) {
                ImGui::PopStyleColor(2);
            }
        };

        presetBtn("Calm", OceanPreset::Calm);
        ImGui::SameLine();
        presetBtn("Moderate", OceanPreset::Moderate);
        ImGui::SameLine();
        presetBtn("Rough", OceanPreset::Rough);
        ImGui::SameLine();
        presetBtn("Storm", OceanPreset::Storm);
    }

    // ── 2. Color Theme Presets ──
    if (ImGui::CollapsingHeader("Color Theme Presets", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Button("Ocean Blue")) {
            oceanParams.deepColor       = glm::vec3(0.012f, 0.085f, 0.165f);
            oceanParams.shallowColor    = glm::vec3(0.030f, 0.280f, 0.340f);
            oceanParams.sssColor        = glm::vec3(0.060f, 0.550f, 0.480f);
            oceanParams.foamColor       = glm::vec3(0.920f, 0.960f, 1.000f);
            oceanParams.skyZenithColor  = glm::vec3(0.140f, 0.340f, 0.660f);
            oceanParams.skyHorizonColor = glm::vec3(0.680f, 0.800f, 0.900f);
            oceanParams.sunElevationDeg = 22.0f;
            renderer.waterColor         = glm::vec3(0.100f, 0.400f, 0.800f);
            renderer.localFoamColor     = glm::vec3(0.940f, 0.970f, 1.000f);
            renderer.clearColor         = glm::vec3(0.050f, 0.050f, 0.100f);
        }
        ImGui::SameLine();
        if (ImGui::Button("Tropical Lagoon")) {
            oceanParams.deepColor       = glm::vec3(0.010f, 0.220f, 0.340f);
            oceanParams.shallowColor    = glm::vec3(0.040f, 0.650f, 0.620f);
            oceanParams.sssColor        = glm::vec3(0.100f, 0.820f, 0.700f);
            oceanParams.foamColor       = glm::vec3(0.950f, 0.990f, 1.000f);
            oceanParams.skyZenithColor  = glm::vec3(0.120f, 0.500f, 0.880f);
            oceanParams.skyHorizonColor = glm::vec3(0.750f, 0.900f, 0.960f);
            oceanParams.sunElevationDeg = 48.0f;
            renderer.waterColor         = glm::vec3(0.060f, 0.620f, 0.660f);
            renderer.localFoamColor     = glm::vec3(0.960f, 0.990f, 1.000f);
            renderer.clearColor         = glm::vec3(0.080f, 0.180f, 0.260f);
        }
        ImGui::SameLine();
        if (ImGui::Button("Golden Sunset")) {
            oceanParams.deepColor       = glm::vec3(0.025f, 0.055f, 0.125f);
            oceanParams.shallowColor    = glm::vec3(0.090f, 0.180f, 0.240f);
            oceanParams.sssColor        = glm::vec3(0.350f, 0.260f, 0.140f);
            oceanParams.foamColor       = glm::vec3(1.000f, 0.880f, 0.760f);
            oceanParams.skyZenithColor  = glm::vec3(0.140f, 0.160f, 0.360f);
            oceanParams.skyHorizonColor = glm::vec3(0.940f, 0.560f, 0.340f);
            oceanParams.sunElevationDeg = 7.0f;
            renderer.waterColor         = glm::vec3(0.120f, 0.240f, 0.420f);
            renderer.localFoamColor     = glm::vec3(1.000f, 0.880f, 0.760f);
            renderer.clearColor         = glm::vec3(0.160f, 0.100f, 0.120f);
        }

        if (ImGui::Button("Stormy North Sea")) {
            oceanParams.deepColor       = glm::vec3(0.015f, 0.040f, 0.065f);
            oceanParams.shallowColor    = glm::vec3(0.055f, 0.130f, 0.145f);
            oceanParams.sssColor        = glm::vec3(0.080f, 0.240f, 0.230f);
            oceanParams.foamColor       = glm::vec3(0.840f, 0.880f, 0.900f);
            oceanParams.skyZenithColor  = glm::vec3(0.120f, 0.160f, 0.220f);
            oceanParams.skyHorizonColor = glm::vec3(0.380f, 0.440f, 0.490f);
            oceanParams.sunElevationDeg = 14.0f;
            renderer.waterColor         = glm::vec3(0.080f, 0.190f, 0.240f);
            renderer.localFoamColor     = glm::vec3(0.850f, 0.890f, 0.910f);
            renderer.clearColor         = glm::vec3(0.080f, 0.100f, 0.120f);
        }
        ImGui::SameLine();
        if (ImGui::Button("Night Moonlit")) {
            oceanParams.deepColor       = glm::vec3(0.004f, 0.015f, 0.045f);
            oceanParams.shallowColor    = glm::vec3(0.012f, 0.055f, 0.115f);
            oceanParams.sssColor        = glm::vec3(0.025f, 0.120f, 0.200f);
            oceanParams.foamColor       = glm::vec3(0.680f, 0.760f, 0.880f);
            oceanParams.skyZenithColor  = glm::vec3(0.015f, 0.025f, 0.075f);
            oceanParams.skyHorizonColor = glm::vec3(0.075f, 0.115f, 0.205f);
            oceanParams.sunElevationDeg = 18.0f;
            renderer.waterColor         = glm::vec3(0.030f, 0.100f, 0.220f);
            renderer.localFoamColor     = glm::vec3(0.700f, 0.780f, 0.900f);
            renderer.clearColor         = glm::vec3(0.015f, 0.020f, 0.045f);
        }
    }

    // ── 3. Ocean & Sky Colors ──
    if (ImGui::CollapsingHeader("Ocean & Sky Shading", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::ColorEdit3("Deep Color", &oceanParams.deepColor.r);
        ImGui::ColorEdit3("Shallow Color", &oceanParams.shallowColor.r);
        ImGui::ColorEdit3("Subsurface Scatter", &oceanParams.sssColor.r);
        ImGui::ColorEdit3("Ocean Foam Color", &oceanParams.foamColor.r);
        ImGui::ColorEdit3("Sky Zenith", &oceanParams.skyZenithColor.r);
        ImGui::ColorEdit3("Sky Horizon", &oceanParams.skyHorizonColor.r);
        ImGui::SliderFloat("Horizon Fog Dist", &oceanParams.fogDistance, 400.0f, 3200.0f, "%.0f m");
        ImGui::SliderFloat("Sun Elevation", &oceanParams.sunElevationDeg, 2.0f, 80.0f, "%.1f deg");
        ImGui::SliderFloat("Sun Azimuth", &oceanParams.sunAzimuthDeg, -180.0f, 180.0f, "%.0f deg");
    }

    // ── 4. Local Water & Scene Colors ──
    if (ImGui::CollapsingHeader("Local Water & Scene Colors", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::ColorEdit3("Local Water Color", &renderer.waterColor.r);
        ImGui::ColorEdit3("Local Foam Color", &renderer.localFoamColor.r);
        ImGui::ColorEdit3("Clear Color", &renderer.clearColor.r);
        if (ImGui::DragFloat3("Light Direction", &renderer.lightDir.x, 0.01f)) {
            if (glm::length(renderer.lightDir) > 1e-4f) {
                renderer.lightDir = glm::normalize(renderer.lightDir);
            }
        }
    }
}
