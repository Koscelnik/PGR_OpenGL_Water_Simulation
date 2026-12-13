#include "simulation/BoatController.h"
#include "simulation/WaterSimulation.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

void BoatController::spawn(const glm::vec3& pos, float initialYawDeg) {
    active = true;
    thirdPersonCamera = true;
    needsCameraSnap = true;

    position = pos;
    position.y += draftOffset;
    prevWakePos = position;
    hasPrevWakePos = false;
    yawDeg = initialYawDeg;
    pitchDeg = 0.0f;
    rollDeg = 0.0f;
    speed = 0.0f;
    verticalVelocity = 0.0f;
    currentSteer = 0.0f;
    cameraOrbitYawOffset = 0.0f;
    wakeTrail.clear();
    wakeEmitTimer = 0.0f;
}

void BoatController::despawn() {
    active = false;
    thirdPersonCamera = false;
    needsCameraSnap = false;
    hasPrevWakePos = false;
    speed = 0.0f;
    verticalVelocity = 0.0f;
    currentSteer = 0.0f;
    wakeTrail.clear();
    wakeEmitTimer = 0.0f;
}

void BoatController::setThirdPersonCamera(bool enabled) {
    if (enabled && !thirdPersonCamera) {
        needsCameraSnap = true;
    }
    thirdPersonCamera = enabled;
}

bool BoatController::consumeCameraSnap() {
    bool snap = needsCameraSnap;
    needsCameraSnap = false;
    return snap;
}

glm::vec3 BoatController::getForward() const {
    float yawRad = glm::radians(yawDeg);
    return glm::normalize(glm::vec3(std::sin(yawRad), 0.0f, std::cos(yawRad)));
}

glm::vec3 BoatController::getLeft() const {
    float yawRad = glm::radians(yawDeg);
    return glm::normalize(glm::vec3(std::cos(yawRad), 0.0f, -std::sin(yawRad)));
}

glm::vec3 BoatController::getCameraLookTarget() const {
    return position + getForward() * 2.5f + glm::vec3(0.0f, 1.3f, 0.0f);
}

void BoatController::update(float dt,
                            float throttleInput,
                            float steerInput,
                            bool boost,
                            const std::function<float(float, float)>& sampleWaterHeight,
                            const std::vector<ObstacleBlock>& obstacles,
                            bool clampToPool,
                            float poolHalfW,
                            float poolHalfH) {
    if (!active) return;

    dt = std::clamp(dt, 0.0f, 0.05f);
    if (dt <= 0.0f) return;

    // Smooth steering response
    float steerSmooth = 1.0f - std::exp(-10.0f * dt);
    currentSteer += (steerInput - currentSteer) * steerSmooth;

    float steerAuthority = 0.35f + 0.65f * std::clamp(std::abs(speed) / 6.0f, 0.0f, 1.0f);
    float steerSign = (speed < -0.5f) ? -1.0f : 1.0f;
    yawDeg += currentSteer * steerSign * turnRateDeg * steerAuthority * dt;
    if (yawDeg > 180.0f)  yawDeg -= 360.0f;
    if (yawDeg < -180.0f) yawDeg += 360.0f;

    // Longitudinal acceleration & water drag
    float effectiveMax = boost ? (maxSpeed * boostMultiplier) : maxSpeed;
    if (throttleInput > 0.01f) {
        speed += throttleInput * acceleration * (boost ? 1.45f : 1.0f) * dt;
    } else if (throttleInput < -0.01f) {
        float brakeFactor = (speed > 0.0f) ? 1.8f : 0.85f;
        speed += throttleInput * acceleration * brakeFactor * dt;
    } else {
        speed *= std::exp(-waterDrag * dt);
        if (std::abs(speed) < 0.03f) speed = 0.0f;
    }
    speed = std::clamp(speed, -reverseMaxSpeed, effectiveMax);

    glm::vec3 fwd = getForward();
    glm::vec3 left = getLeft();
    glm::vec3 nextPos = position + fwd * (speed * dt);

    // Clamp to pool edges when driving inside LocalPool mode
    if (clampToPool) {
        float margin = std::max(hullLength * 0.52f, 2.0f);
        if (nextPos.x < -poolHalfW + margin) {
            nextPos.x = -poolHalfW + margin;
            speed *= 0.4f;
        } else if (nextPos.x > poolHalfW - margin) {
            nextPos.x = poolHalfW - margin;
            speed *= 0.4f;
        }
        if (nextPos.z < -poolHalfH + margin) {
            nextPos.z = -poolHalfH + margin;
            speed *= 0.4f;
        } else if (nextPos.z > poolHalfH - margin) {
            nextPos.z = poolHalfH - margin;
            speed *= 0.4f;
        }
    }

    // Simple obstacle block collision (bow, center, stern)
    if (!obstacles.empty()) {
        glm::vec3 probes[3] = {
            nextPos,
            nextPos + fwd * (hullLength * 0.42f),
            nextPos - fwd * (hullLength * 0.42f)
        };
        for (const auto& block : obstacles) {
            if (!block.enabled) continue;
            bool hit = false;
            for (const auto& p : probes) {
                if (block.intersectsWater(p.x, p.z, nextPos.y - draftOffset)) {
                    hit = true;
                    break;
                }
            }
            if (hit) {
                glm::vec2 pushXZ(nextPos.x - block.position.x, nextPos.z - block.position.z);
                float len = glm::length(pushXZ);
                glm::vec2 pushDir = (len > 1e-4f) ? (pushXZ / len) : glm::vec2(-fwd.x, -fwd.z);
                nextPos.x = position.x + pushDir.x * 0.25f;
                nextPos.z = position.z + pushDir.y * 0.25f;
                speed *= 0.35f;
                break;
            }
        }
    }

    position.x = nextPos.x;
    position.z = nextPos.z;

    // 4-point wave buoyancy (Bow, Stern, Port/Left, Starboard/Right)
    glm::vec3 bowPos   = position + fwd * (hullLength * 0.42f);
    glm::vec3 sternPos = position - fwd * (hullLength * 0.42f);
    glm::vec3 leftPos  = position + left * (hullWidth * 0.45f);
    glm::vec3 rightPos = position - left * (hullWidth * 0.45f);

    float hBow   = sampleWaterHeight ? sampleWaterHeight(bowPos.x, bowPos.z) : 0.0f;
    float hStern = sampleWaterHeight ? sampleWaterHeight(sternPos.x, sternPos.z) : 0.0f;
    float hLeft  = sampleWaterHeight ? sampleWaterHeight(leftPos.x, leftPos.z) : 0.0f;
    float hRight = sampleWaterHeight ? sampleWaterHeight(rightPos.x, rightPos.z) : 0.0f;

    float targetY = 0.25f * (hBow + hStern + hLeft + hRight) + draftOffset;
    float springForce = (targetY - position.y) * 28.0f - verticalVelocity * 6.5f;
    verticalVelocity += springForce * dt;
    position.y += verticalVelocity * dt;

    float targetPitch = glm::degrees(-std::atan2(hBow - hStern, hullLength * 0.84f));
    float turnBank = -currentSteer * std::clamp(speed / std::max(maxSpeed, 1.0f), -0.5f, 1.0f) * 7.5f;
    float targetRoll = glm::degrees(std::atan2(hLeft - hRight, hullWidth * 0.90f)) + turnBank;

    targetPitch = std::clamp(targetPitch, -32.0f, 32.0f);
    targetRoll  = std::clamp(targetRoll, -32.0f, 32.0f);

    float rotLerp = 1.0f - std::exp(-8.0f * dt);
    pitchDeg += (targetPitch - pitchDeg) * rotLerp;
    rollDeg  += (targetRoll - rollDeg) * rotLerp;

    // Age and emit persistent foam wake trail
    for (auto& sample : wakeTrail) {
        sample.age += dt;
        sample.width += dt * (0.36f + 0.08f * sample.baseStrength);
    }
    wakeTrail.erase(
        std::remove_if(wakeTrail.begin(), wakeTrail.end(),
                       [](const WakeSample& s) { return s.age >= 10.0f; }),
        wakeTrail.end());

    if (enableWake) {
        wakeEmitTimer += dt;
        float speedAbs = std::abs(speed);
        float speedNorm = std::clamp(speedAbs / std::max(maxSpeed, 1.0f), 0.0f, 1.6f);

        if (speedAbs > 0.35f || std::abs(verticalVelocity) > 0.15f) {
            glm::vec2 sternXZ(position.x - fwd.x * (hullLength * 0.42f),
                              position.z - fwd.z * (hullLength * 0.42f));
            float minEmitDist = std::clamp(0.75f + speedAbs * 0.045f, 0.75f, 1.50f);
            bool shouldEmit = wakeTrail.empty() ||
                              glm::distance(sternXZ, wakeTrail.back().pos) >= minEmitDist ||
                              wakeEmitTimer >= 0.16f;
            if (shouldEmit) {
                float baseStr = std::clamp(0.35f + 0.85f * speedNorm, 0.25f, 1.25f) *
                                std::clamp(wakeStrength / 4.2f, 0.25f, 2.0f);
                float initW = std::max(hullWidth * 0.52f, wakeRadius * 0.65f);
                wakeTrail.push_back({ sternXZ, initW, baseStr, 0.0f });
                if (wakeTrail.size() > static_cast<size_t>(MAX_WAKE_POINTS - 2)) {
                    wakeTrail.erase(wakeTrail.begin());
                }
                wakeEmitTimer = 0.0f;
            }
        }
    } else {
        wakeTrail.clear();
        wakeEmitTimer = 0.0f;
    }
}

void BoatController::emitWake(WaterSimulation& sim, float dt, float totalTime, float throttleInput) {
    if (!active || !enableWake) return;

    float safeDt = std::clamp(dt, 0.004f, 0.033f);
    float speedAbs = std::abs(speed);
    float speedNorm = std::clamp(speedAbs / std::max(maxSpeed, 1.0f), 0.0f, 1.6f);

    glm::vec3 fwd = getForward();
    glm::vec3 wakeAnchor = position + fwd * (hullLength * 0.25f);

    if (speedAbs > 0.25f) {
        // Continuous wake path interpolation (matching mouse wake strength & spacing)
        float totalImpulse = wakeStrength * (0.55f + 1.45f * speedNorm) * safeDt * 18.0f;

        if (hasPrevWakePos) {
            float moveDist = glm::distance(glm::vec2(wakeAnchor.x, wakeAnchor.z),
                                           glm::vec2(prevWakePos.x, prevWakePos.z));
            int subSteps = std::clamp(static_cast<int>(std::ceil(moveDist / std::max(wakeRadius * 0.35f, 0.25f))), 1, 6);
            float stepImpulse = totalImpulse / static_cast<float>(subSteps);
            for (int i = 1; i <= subSteps; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(subSteps);
                glm::vec3 p = glm::mix(prevWakePos, wakeAnchor, t);
                sim.addDisturbance(p.x, p.z, wakeRadius, stepImpulse);
            }
        } else {
            sim.addDisturbance(wakeAnchor.x, wakeAnchor.z, wakeRadius, totalImpulse);
        }

        // Trailing stern wash pulsing at same polarity so it reinforces white foam instead of cancelling V-wake
        glm::vec3 stern = position - fwd * (hullLength * 0.52f);
        float propOsc = 0.55f + 0.45f * std::sin(totalTime * 16.0f);
        float sternImpulse = wakeStrength * (0.35f + 0.90f * speedNorm + 0.35f * std::abs(throttleInput))
                           * propOsc * safeDt * 10.0f;
        sim.addDisturbance(stern.x, stern.z, wakeRadius * 0.85f, sternImpulse);
    } else if (std::abs(verticalVelocity) > 0.12f || std::abs(currentSteer) > 0.08f) {
        // Gentle idle heave / turn ripple
        float idleImpulse = wakeStrength * (0.25f + std::abs(verticalVelocity) * 0.4f + std::abs(currentSteer) * 0.35f) * safeDt * 6.0f;
        sim.addDisturbance(position.x, position.z, wakeRadius * 1.15f, idleImpulse);
    }

    prevWakePos = wakeAnchor;
    hasPrevWakePos = true;
}

std::vector<BoatRenderPart> BoatController::getRenderParts() const {
    std::vector<BoatRenderPart> parts;
    if (!active) return parts;

    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(pitchDeg), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rollDeg), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, glm::vec3(hullWidth, hullHeight, hullLength));

    parts.push_back({model, hullColor});
    return parts;
}

void BoatController::getWakeUniformData(glm::vec4 outPoints[MAX_WAKE_POINTS], int& outCount, glm::vec4& outBounds) const {
    outCount = 0;
    outBounds = glm::vec4(0.0f);
    if (!enableWake) return;

    float minX =  1e9f, minZ =  1e9f;
    float maxX = -1e9f, maxZ = -1e9f;
    float maxW = 0.0f;

    auto pushPoint = [&](const glm::vec2& p, float w, float s) {
        if (outCount >= MAX_WAKE_POINTS) return;
        outPoints[outCount++] = glm::vec4(p.x, p.y, w, s);
        minX = std::min(minX, p.x);
        minZ = std::min(minZ, p.y);
        maxX = std::max(maxX, p.x);
        maxZ = std::max(maxZ, p.y);
        maxW = std::max(maxW, w);
    };

    for (const auto& sample : wakeTrail) {
        if (outCount >= MAX_WAKE_POINTS - 2) break;
        float life = std::clamp(1.0f - sample.age / 10.0f, 0.0f, 1.0f);
        float s = sample.baseStrength * std::pow(life, 1.35f);
        if (s > 0.005f) {
            pushPoint(sample.pos, sample.width, s);
        }
    }

    if (active) {
        glm::vec3 fwd = getForward();
        float speedNorm = std::clamp(std::abs(speed) / std::max(maxSpeed, 1.0f), 0.0f, 1.6f);
        float liveStr = std::clamp(0.28f + 0.90f * speedNorm, 0.25f, 1.35f) *
                        std::clamp(wakeStrength / 4.2f, 0.25f, 2.0f);
        float sternW = std::max(hullWidth * 0.55f, wakeRadius * 0.65f);
        glm::vec2 sternXZ(position.x - fwd.x * (hullLength * 0.42f),
                          position.z - fwd.z * (hullLength * 0.42f));
        glm::vec2 midBowXZ(position.x + fwd.x * (hullLength * 0.20f),
                           position.z + fwd.z * (hullLength * 0.20f));
        pushPoint(sternXZ, sternW, liveStr);
        pushPoint(midBowXZ, hullWidth * 0.42f, liveStr * 0.72f);
    }

    if (outCount >= 2) {
        float pad = maxW + 1.5f;
        outBounds = glm::vec4(minX - pad, minZ - pad, maxX + pad, maxZ + pad);
    }
}
