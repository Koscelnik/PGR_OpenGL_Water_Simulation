#pragma once
#include "ui/IPanel.h"
#include "ocean/OceanParams.h"

class WaterSimulation;
class WaterMesh;
class ObstacleManager;

class LocalSimulationPanel : public IPanel {
public:
    LocalSimulationPanel(WaterSimulation& sim,
                         WaterMesh& mesh,
                         ObstacleManager& obstacles,
                         OceanParams& oceanParams,
                         WaterSceneMode& sceneMode)
        : sim(sim),
          mesh(mesh),
          obstacles(obstacles),
          oceanParams(oceanParams),
          sceneMode(sceneMode) {}

    const char* getTitle() const override { return "Local Simulation"; }
    void render() override;

private:
    WaterSimulation& sim;
    WaterMesh& mesh;
    ObstacleManager& obstacles;
    OceanParams& oceanParams;
    WaterSceneMode& sceneMode;

    int newGridW = 128;
    int newGridH = 128;
    float newSpacing = 0.5f;
};
