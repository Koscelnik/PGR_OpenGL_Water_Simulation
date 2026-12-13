#pragma once
#include "ui/IPanel.h"
#include "ocean/OceanParams.h"

class Renderer;

class ColorsPresetsPanel : public IPanel {
public:
    ColorsPresetsPanel(OceanParams& oceanParams, Renderer& renderer)
        : oceanParams(oceanParams), renderer(renderer) {}

    const char* getTitle() const override { return "Colors & Presets"; }
    void render() override;

private:
    OceanParams& oceanParams;
    Renderer& renderer;
};
