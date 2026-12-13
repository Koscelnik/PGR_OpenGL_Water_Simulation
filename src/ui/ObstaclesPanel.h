#pragma once
#include "ui/IPanel.h"
#include "simulation/InteractionSettings.h"
#include "ocean/OceanParams.h"

class ObstacleManager;
class Camera;

class ObstaclesPanel : public IPanel {
public:
    ObstaclesPanel(ObstacleManager& obstacles,
                   InteractionSettings& interaction,
                   Camera& camera,
                   WaterSceneMode& sceneMode)
        : obstacles(obstacles),
          interaction(interaction),
          camera(camera),
          sceneMode(sceneMode) {}

    const char* getTitle() const override { return "Obstacles"; }
    void render() override;

private:
    ObstacleManager& obstacles;
    InteractionSettings& interaction;
    Camera& camera;
    WaterSceneMode& sceneMode;
};
