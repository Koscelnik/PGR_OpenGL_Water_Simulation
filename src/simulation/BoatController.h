#pragma once
#include "simulation/ObstacleBlock.h"
#include <glm/glm.hpp>
#include <functional>
#include <vector>

class WaterSimulation;

struct BoatRenderPart {
    glm::mat4 model{1.0f};
    glm::vec3 color{1.0f};
};

/// Drivable 3D boat built as a stylized multi-block hull + cabin assembly.
/// Floats buoyantly on local or ocean waves, collides with obstacle blocks,
/// emits bow/V-wake/stern ripples into WaterSimulation, and provides third-person camera targets.
class BoatController {
public:
    void spawn(const glm::vec3& pos, float initialYawDeg);
    void despawn();

    void update(float dt,
                float throttleInput,
                float steerInput,
                bool boost,
                const std::function<float(float, float)>& sampleWaterHeight,
                const std::vector<ObstacleBlock>& obstacles,
                bool clampToPool,
                float poolHalfW,
                float poolHalfH);

    void emitWake(WaterSimulation& sim, float dt, float totalTime, float throttleInput);

    static constexpr int MAX_WAKE_POINTS = 48;
    void getWakeUniformData(glm::vec4 outPoints[MAX_WAKE_POINTS], int& outCount, glm::vec4& outBounds) const;

    std::vector<BoatRenderPart> getRenderParts() const;

    bool isActive() const { return active; }
    bool isThirdPersonCamera() const { return thirdPersonCamera; }
    void setThirdPersonCamera(bool enabled);
    bool consumeCameraSnap();
    void triggerCameraSnap() { needsCameraSnap = true; }

    glm::vec3 getPosition() const { return position; }
    glm::vec3 getForward() const;
    glm::vec3 getLeft() const;
    glm::vec3 getCameraLookTarget() const;
    float     getIdealCameraYaw() const { return yawDeg + 180.0f + cameraOrbitYawOffset; }

    float getYaw() const { return yawDeg; }
    float getPitch() const { return pitchDeg; }
    float getRoll() const { return rollDeg; }
    float getSpeed() const { return speed; }

    // Driving & physical parameters (editable in UI)
    float maxSpeed        = 18.0f;
    float boostMultiplier = 1.65f;
    float reverseMaxSpeed = 6.0f;
    float acceleration    = 14.0f;
    float waterDrag       = 1.6f;
    float turnRateDeg     = 68.0f;

    float hullLength  = 5.6f;
    float hullWidth   = 2.4f;
    float hullHeight  = 1.0f;
    float draftOffset = 0.22f;

    // Wake generation
    bool  enableWake   = true;
    float wakeStrength = 4.2f;
    float wakeRadius   = 1.80f;

    // Third-person camera settings
    float cameraDistance       = 18.0f;
    float cameraPitch          = 20.0f;
    float cameraOrbitYawOffset = 0.0f;

    // Appearance (single-box boat)
    glm::vec3 hullColor = glm::vec3(0.68f, 0.28f, 0.14f);

private:
    bool active = false;
    bool thirdPersonCamera = false;
    bool needsCameraSnap = false;

    glm::vec3 position{0.0f};
    glm::vec3 prevWakePos{0.0f};
    bool      hasPrevWakePos = false;
    float yawDeg = 0.0f;
    float pitchDeg = 0.0f;
    float rollDeg = 0.0f;
    float speed = 0.0f;
    float verticalVelocity = 0.0f;
    float currentSteer = 0.0f;

    struct WakeSample {
        glm::vec2 pos{0.0f};
        float width = 1.0f;
        float baseStrength = 0.0f;
        float age = 0.0f;
    };
    std::vector<WakeSample> wakeTrail;
    float wakeEmitTimer = 0.0f;
};
