#pragma once
#include "ui/IPanel.h"
#include "ocean/OceanParams.h"

class Camera;

class GlobalSimulationPanel : public IPanel {
public:
    GlobalSimulationPanel(OceanParams& oceanParams,
                          Camera& camera,
                          WaterSceneMode& sceneMode)
        : oceanParams(oceanParams),
          camera(camera),
          sceneMode(sceneMode) {}

    const char* getTitle() const override { return "Global Simulation"; }
    void render() override;

private:
    OceanParams& oceanParams;
    Camera& camera;
    WaterSceneMode& sceneMode;
};
