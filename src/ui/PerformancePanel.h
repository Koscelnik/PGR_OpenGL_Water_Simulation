#pragma once
#include "ui/IPanel.h"
#include "ocean/OceanParams.h"

class Renderer;
class Window;
class WaterMesh;
class ObstacleManager;

class PerformancePanel : public IPanel {
public:
    PerformancePanel(Renderer& renderer,
                     Window& window,
                     OceanParams& oceanParams,
                     WaterMesh& mesh,
                     ObstacleManager& obstacles,
                     WaterSceneMode& sceneMode)
        : renderer(renderer),
          window(window),
          oceanParams(oceanParams),
          mesh(mesh),
          obstacles(obstacles),
          sceneMode(sceneMode) {}

    const char* getTitle() const override { return "Performance & Debug"; }
    void render() override;

private:
    Renderer& renderer;
    Window& window;
    OceanParams& oceanParams;
    WaterMesh& mesh;
    ObstacleManager& obstacles;
    WaterSceneMode& sceneMode;
};
