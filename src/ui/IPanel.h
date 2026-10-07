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

    bool visible = true;
};
