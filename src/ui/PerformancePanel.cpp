#include "ui/PerformancePanel.h"
#include "debug/Profiler.h"
#include "renderer/Renderer.h"
#include "core/Window.h"
#include "simulation/WaterMesh.h"
#include "simulation/ObstacleManager.h"
#include <glad/gl.h>
#include <imgui.h>

void PerformancePanel::render() {
    auto& prof = Profiler::instance();

    // ── 1. GPU & Hardware Info ──
    if (ImGui::CollapsingHeader("GPU & Hardware", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* gpuRenderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        const char* gpuVendor   = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
        const char* glVer       = reinterpret_cast<const char*>(glGetString(GL_VERSION));
        const char* glslVer     = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));

        GLint msaaSamples = 0;
        glGetIntegerv(GL_SAMPLES, &msaaSamples);

        const auto& oceanRenderer = renderer.getOceanRenderer();
        const auto& oMesh = oceanRenderer.getMesh();

        ImGui::TextWrapped("GPU: %s", gpuRenderer ? gpuRenderer : "Unknown");
        ImGui::TextDisabled("Vendor: %s", gpuVendor ? gpuVendor : "Unknown");
        ImGui::TextDisabled("OpenGL: %s", glVer ? glVer : "Unknown");
        ImGui::TextDisabled("GLSL: %s", glslVer ? glslVer : "Unknown");
        ImGui::Text("Viewport: %d x %d | MSAA: %dx | Max Tess: %d",
                    window.getWidth(), window.getHeight(),
                    msaaSamples, oceanRenderer.getMaxHardwareTessLevel());
        ImGui::TextDisabled("Ocean: %d rings, %d patches | Local: %d verts, %d tris | Obs cells: %d",
                            oMesh.getRingCount(), oMesh.getPatchCount(),
                            mesh.getVertexCount(), mesh.getTriangleCount(),
                            obstacles.getObstacleCellCount());
    }

    // ── 2. GPU Controls ──
    if (ImGui::CollapsingHeader("GPU Controls", ImGuiTreeNodeFlags_DefaultOpen)) {
        bool vsync = window.isVSync();
        if (ImGui::Checkbox("VSync", &vsync)) {
            window.setVSync(vsync);
        }
        ImGui::SameLine();
        ImGui::Checkbox("MSAA", &renderer.msaaEnabled);
        ImGui::SameLine();
        ImGui::Checkbox("Wireframe", &renderer.wireframe);

        ImGui::Checkbox("Frustum Culling (TCS)", &oceanParams.enableFrustumCulling);
    }

    // ── 3. Debug Views & Presets ──
    if (ImGui::CollapsingHeader("Debug Views & Presets", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* debugItems[] = {
            "Shaded Ocean",
            "LOD Rings",
            "Tessellation Heatmap",
            "World Normals",
            "Simulation Borders"
        };
        int dbg = static_cast<int>(oceanParams.debugView);
        if (ImGui::Combo("Ocean Debug View", &dbg, debugItems, 5)) {
            oceanParams.debugView = static_cast<OceanDebugView>(dbg);
        }

        ImGui::Text("Debug Presets:");
        if (ImGui::Button("Normal Shaded")) {
            oceanParams.debugView = OceanDebugView::Shaded;
            renderer.wireframe = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("Simulation Borders")) {
            oceanParams.debugView = OceanDebugView::SimBorders;
            renderer.wireframe = false;
        }
        if (ImGui::Button("LOD Rings + Wire")) {
            oceanParams.debugView = OceanDebugView::LodRings;
            renderer.wireframe = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Tess Heatmap")) {
            oceanParams.debugView = OceanDebugView::TessHeatmap;
            renderer.wireframe = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("World Normals")) {
            oceanParams.debugView = OceanDebugView::Normals;
            renderer.wireframe = false;
        }
        if (sceneMode == WaterSceneMode::LocalPool) {
            ImGui::TextDisabled("Note: Ocean Debug Views apply in Ocean / Hybrid modes.");
        }
    }

    // ── 4. Frame Timing & CPU Profiler ──
    if (ImGui::CollapsingHeader("Frame Timing & Profiler", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("FPS: %.1f | Frame: %.2f ms | Mem: %.1f MB",
                    prof.getFPS(), prof.getFrameTimeMs(), prof.getMemoryUsageMB());

        const auto& history = prof.getFrameTimeHistory();
        int offset = prof.getFrameTimeHistoryIdx();
        ImGui::PlotLines("Frame (ms)", history.data(), Profiler::HISTORY_SIZE,
                         offset, nullptr, 0.0f, 33.3f, ImVec2(-1, 55));

        if (ImGui::TreeNode("CPU Section Timings")) {
            for (const auto& [name, section] : prof.getSections()) {
                ImGui::Text("  %s: %.3f ms", name.c_str(), section.cpuTimeMs);
                ImGui::PlotLines(("##" + name).c_str(), section.history.data(),
                                 ProfileSection::HISTORY_SIZE, section.historyIdx,
                                 nullptr, 0.0f, 10.0f, ImVec2(-1, 28));
            }
            ImGui::TreePop();
        }
    }
}
