#pragma once

enum class InteractionMode {
    DisturbWater = 0,
    PlaceBlock   = 1,
    PlaceBoat    = 2
};

struct InteractionSettings {
    InteractionMode mode = InteractionMode::DisturbWater;
    float brushRadius = 1.6f;
    float disturbanceStrength = 2.5f;
    bool showCursor = true;
};
