#pragma once
#include <glm/glm.hpp>

enum class InteractionMode {
    DisturbWater   = 0,
    PlaceBoat      = 1,
    ObstaclePlace  = 2,
    ObstacleMove   = 3,
    ObstacleRotate = 4,
    ObstacleScale  = 5,
    ObstacleDelete = 6
};

struct InteractionSettings {
    InteractionMode mode = InteractionMode::DisturbWater;
    float brushRadius = 1.6f;
    float disturbanceStrength = 2.5f;
    bool showCursor = true;

    // Obstacle cursor / placement settings
    glm::vec3 newBlockSize    = glm::vec3(6.0f, 1.8f, 2.5f);
    float     newBlockYaw     = 0.0f;
    float     newBlockHeightY = 0.6f;
    glm::vec3 newBlockColor   = glm::vec3(0.52f, 0.56f, 0.62f);
    bool      snapToGrid      = false;
    float     gridSnapSize    = 1.0f;
    bool      angleSnap       = false;
    float     angleSnapDeg    = 15.0f;

    bool isObstacleMode() const {
        return mode == InteractionMode::ObstaclePlace ||
               mode == InteractionMode::ObstacleMove ||
               mode == InteractionMode::ObstacleRotate ||
               mode == InteractionMode::ObstacleScale ||
               mode == InteractionMode::ObstacleDelete;
    }
};
