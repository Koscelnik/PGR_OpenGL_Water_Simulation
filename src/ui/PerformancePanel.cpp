#include "ui/PerformancePanel.h"
#include "debug/Profiler.h"
#include "renderer/Renderer.h"
#include <imgui.h>

void PerformancePanel::render() {
    auto& prof = Profiler::instance();

    // ── Performance Overview ──
    ImGui::Text("FPS:        %.1f", prof.getFPS());
    ImGui::Text("Frame Time: %.2f ms", prof.getFrameTimeMs());
    ImGui::Text("Memory:     %.1f MB", prof.getMemoryUsageMB());

    // Frame time graph
    const auto& history = prof.getFrameTimeHistory();
    int offset = prof.getFrameTimeHistoryIdx();
    ImGui::PlotLines("Frame (ms)", history.data(), Profiler::HISTORY_SIZE,
                     offset, nullptr, 0.0f, 33.3f, ImVec2(0, 60));

    ImGui::Separator();

    // ── CPU Section Timings ──
    ImGui::Text("CPU Sections:");
    for (const auto& [name, section] : prof.getSections()) {
        ImGui::Text("  %s: %.3f ms", name.c_str(), section.cpuTimeMs);
        ImGui::PlotLines(("##" + name).c_str(), section.history.data(),
                         ProfileSection::HISTORY_SIZE, section.historyIdx,
                         nullptr, 0.0f, 10.0f, ImVec2(0, 30));
    }

    ImGui::Separator();

    // ── Rendering Options ──
    ImGui::Text("Rendering");
    ImGui::Checkbox("Wireframe", &renderer.wireframe);
    ImGui::ColorEdit3("Water Color", &renderer.waterColor.x);
    ImGui::ColorEdit3("Clear Color", &renderer.clearColor.x);
    ImGui::SliderFloat("Ambient",        &renderer.ambientStrength, 0.0f, 1.0f);
    ImGui::SliderFloat("Specular Power", &renderer.specularPower,   1.0f, 256.0f);
    ImGui::DragFloat3("Light Direction", &renderer.lightDir.x, 0.01f);
}
