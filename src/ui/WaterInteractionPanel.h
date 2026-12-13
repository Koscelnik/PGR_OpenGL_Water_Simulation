#pragma once
#include "ui/IPanel.h"
#include "simulation/InteractionSettings.h"
#include "ocean/OceanParams.h"

class BoatController;
class ObstacleManager;
class Camera;

class WaterInteractionPanel : public IPanel {
public:
    WaterInteractionPanel(InteractionSettings& interaction,
                          BoatController& boat,
                          ObstacleManager& obstacles,
                          Camera& camera,
                          WaterSceneMode& sceneMode)
        : interaction(interaction),
          boat(boat),
          obstacles(obstacles),
          camera(camera),
          sceneMode(sceneMode) {}

    const char* getTitle() const override { return "Water Interaction"; }
    void render() override;

private:
    InteractionSettings& interaction;
    BoatController& boat;
    ObstacleManager& obstacles;
    Camera& camera;
    WaterSceneMode& sceneMode;
};
