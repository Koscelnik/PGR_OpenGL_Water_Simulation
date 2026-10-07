#pragma once
#include "ui/IPanel.h"

class Renderer;

class PerformancePanel : public IPanel {
public:
    PerformancePanel(Renderer& renderer) : renderer(renderer) {}

    const char* getTitle() const override { return "Performance & Debug"; }
    void render() override;

private:
    Renderer& renderer;
};
