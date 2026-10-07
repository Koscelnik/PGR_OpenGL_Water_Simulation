#pragma once
#include "ui/IPanel.h"
#include "simulation/InteractionSettings.h"
#include "simulation/ObstacleManager.h"
#include "renderer/Renderer.h"

class WaterSimulation;
class WaterMesh;

class SimulationPanel : public IPanel {
public:
    SimulationPanel(WaterSimulation& sim, WaterMesh& mesh,
                    ObstacleManager& obstacles, InteractionSettings& interaction,
                    Renderer& renderer)
        : sim(sim), mesh(mesh), obstacles(obstacles),
          interaction(interaction), renderer(renderer) {}

    const char* getTitle() const override { return "Water Simulation & Controls"; }
    void render() override;

private:
    WaterSimulation& sim;
    WaterMesh& mesh;
    ObstacleManager& obstacles;
    InteractionSettings& interaction;
    Renderer& renderer;

    int newGridW = 128;
    int newGridH = 128;
    float newSpacing = 0.5f;
};
