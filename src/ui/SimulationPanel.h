#pragma once
#include "ui/IPanel.h"
#include "simulation/InteractionSettings.h"
#include "simulation/ObstacleManager.h"
#include "renderer/Renderer.h"
#include "renderer/Camera.h"
#include "ocean/OceanParams.h"

class WaterSimulation;
class WaterMesh;
class BoatController;

class SimulationPanel : public IPanel {
public:
    SimulationPanel(WaterSimulation& sim, WaterMesh& mesh,
                    ObstacleManager& obstacles, InteractionSettings& interaction,
                    Renderer& renderer, WaterSceneMode& sceneMode,
                    OceanParams& oceanParams, Camera& camera,
                    BoatController& boat)
        : sim(sim), mesh(mesh), obstacles(obstacles),
          interaction(interaction), renderer(renderer),
          sceneMode(sceneMode), oceanParams(oceanParams), camera(camera),
          boat(boat) {}

    const char* getTitle() const override { return "Water Simulation & Controls"; }
    void render() override;

private:
    void renderBoatControls();
    void renderLocalWaterControls();
    void renderInfiniteOceanControls();

    WaterSimulation& sim;
    WaterMesh& mesh;
    ObstacleManager& obstacles;
    InteractionSettings& interaction;
    Renderer& renderer;
    WaterSceneMode& sceneMode;
    OceanParams& oceanParams;
    Camera& camera;
    BoatController& boat;

    int newGridW = 128;
    int newGridH = 128;
    float newSpacing = 0.5f;
};
