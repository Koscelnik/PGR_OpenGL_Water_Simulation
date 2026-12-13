#pragma once
#include "ui/IPanel.h"
#include "ocean/OceanParams.h"
#include <vector>
#include <memory>

struct GLFWwindow;

class UIManager {
public:
    bool init(GLFWwindow* window);

    /// Register a new UI panel
    template<typename T, typename... Args>
    T& addPanel(Args&&... args) {
        auto panel = std::make_unique<T>(std::forward<Args>(args)...);
        T& ref = *panel;
        panels.push_back(std::move(panel));
        return ref;
    }

    void setSceneModePtr(WaterSceneMode* modePtr) { sceneModePtr = modePtr; }

    void beginFrame();
    void render();
    void endFrame();
    void destroy();

    bool wantCaptureMouse() const;
    bool wantCaptureKeyboard() const;

private:
    std::vector<std::unique_ptr<IPanel>> panels;
    WaterSceneMode* sceneModePtr = nullptr;
};
