#include "ui/UIManager.h"
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>

bool UIManager::init(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding  = 4.0f;
    style.GrabRounding   = 4.0f;
    style.Alpha          = 0.95f;

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 410");

    return true;
}

void UIManager::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UIManager::render() {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("Panels")) {
            for (auto& panel : panels) {
                ImGui::MenuItem(panel->getTitle(), nullptr, &panel->visible);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Show All")) {
                for (auto& panel : panels) panel->visible = true;
            }
            if (ImGui::MenuItem("Hide All")) {
                for (auto& panel : panels) panel->visible = false;
            }
            ImGui::EndMenu();
        }

        ImGui::Separator();

        // Quick-toggle buttons for every panel
        for (size_t i = 0; i < panels.size(); ++i) {
            auto& panel = panels[i];
            ImGui::PushID(static_cast<int>(i));
            if (panel->visible) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.45f, 0.72f, 0.85f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.24f, 0.55f, 0.85f, 0.95f));
            } else {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.18f, 0.22f, 0.45f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.28f, 0.28f, 0.34f, 0.75f));
            }
            if (ImGui::SmallButton(panel->getTitle())) {
                panel->visible = !panel->visible;
            }
            ImGui::PopStyleColor(2);
            ImGui::PopID();
        }

        // Quick Scene Mode switcher
        if (sceneModePtr != nullptr) {
            ImGui::Separator();
            ImGui::TextDisabled("Mode:");
            auto drawModeBtn = [&](const char* label, WaterSceneMode mode) {
                bool active = (*sceneModePtr == mode);
                if (active) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.58f, 0.42f, 0.90f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.68f, 0.50f, 0.95f));
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.18f, 0.22f, 0.45f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.28f, 0.28f, 0.34f, 0.75f));
                }
                if (ImGui::SmallButton(label)) {
                    *sceneModePtr = mode;
                }
                ImGui::PopStyleColor(2);
            };
            drawModeBtn("Local", WaterSceneMode::LocalPool);
            drawModeBtn("Ocean", WaterSceneMode::InfiniteOcean);
            drawModeBtn("Hybrid", WaterSceneMode::HybridOcean);
        }

        ImGui::EndMainMenuBar();
    }

    // Render each visible panel
    for (auto& panel : panels) {
        if (panel->visible) {
            if (panel->defaultPosX >= 0.0f && panel->defaultPosY >= 0.0f) {
                ImGui::SetNextWindowPos(ImVec2(panel->defaultPosX, panel->defaultPosY), ImGuiCond_FirstUseEver);
            }
            if (panel->defaultWidth > 0.0f) {
                ImGui::SetNextWindowSize(ImVec2(panel->defaultWidth, panel->defaultHeight), ImGuiCond_FirstUseEver);
            }
            if (ImGui::Begin(panel->getTitle(), &panel->visible)) {
                panel->render();
            }
            ImGui::End();
        }
    }
}

void UIManager::endFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void UIManager::destroy() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

bool UIManager::wantCaptureMouse() const {
    return ImGui::GetIO().WantCaptureMouse;
}

bool UIManager::wantCaptureKeyboard() const {
    return ImGui::GetIO().WantCaptureKeyboard;
}
