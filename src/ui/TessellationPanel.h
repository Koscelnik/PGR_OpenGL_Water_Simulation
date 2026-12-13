#pragma once
#include "ui/IPanel.h"
#include "ocean/OceanParams.h"

class Renderer;
class Camera;

class TessellationPanel : public IPanel {
public:
    TessellationPanel(Renderer& renderer,
                      OceanParams& oceanParams,
                      Camera& camera,
                      WaterSceneMode& sceneMode)
        : renderer(renderer),
          oceanParams(oceanParams),
          camera(camera),
          sceneMode(sceneMode) {}

    const char* getTitle() const override { return "Tessellation"; }
    void render() override;

private:
    Renderer& renderer;
    OceanParams& oceanParams;
    Camera& camera;
    WaterSceneMode& sceneMode;
};
