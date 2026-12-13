#pragma once
#include "ui/IPanel.h"
#include "ocean/OceanParams.h"

class Renderer;

class FragmentShadersPanel : public IPanel {
public:
    FragmentShadersPanel(Renderer& renderer,
                         OceanParams& oceanParams,
                         WaterSceneMode& sceneMode)
        : renderer(renderer),
          oceanParams(oceanParams),
          sceneMode(sceneMode) {}

    const char* getTitle() const override { return "Fragment Shaders"; }
    void render() override;

private:
    Renderer& renderer;
    OceanParams& oceanParams;
    WaterSceneMode& sceneMode;
};
