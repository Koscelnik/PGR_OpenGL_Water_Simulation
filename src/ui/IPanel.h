#pragma once

/// Abstract interface for UI panels.
/// To add a new panel:
///   1. Create a class inheriting from IPanel
///   2. Implement getTitle() and render()
///   3. Register in Application::init() via ui.addPanel<YourPanel>(args...)
class IPanel {
public:
    virtual ~IPanel() = default;

    /// Panel window title (shown in title bar and Panels menu)
    virtual const char* getTitle() const = 0;

    /// Render panel content (called inside ImGui::Begin/End)
    virtual void render() = 0;

    void setDefaultLayout(bool isVisible, float x, float y, float w = 340.0f, float h = 0.0f) {
        visible = isVisible;
        defaultPosX = x;
        defaultPosY = y;
        defaultWidth = w;
        defaultHeight = h;
    }

    bool visible = false;
    float defaultPosX = -1.0f;
    float defaultPosY = -1.0f;
    float defaultWidth = 340.0f;
    float defaultHeight = 0.0f;
};
