#include "renderer/Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

void Camera::init(float dist, float p, float y, glm::vec3 tgt) {
    distance = dist;
    pitch = p;
    yaw = y;
    target = tgt;
}

void Camera::update(float scrollDelta, float dragDx, float dragDy, bool dragging) {
    if (dragging) {
        yaw += dragDx * sensitivity;
        pitch -= dragDy * sensitivity;
        pitch = std::clamp(pitch, minPitch, 89.0f);
    }

    distance -= scrollDelta * zoomSpeed;
    distance = std::clamp(distance, minDistance, maxDistance);
}

void Camera::panHorizontal(float forwardInput, float rightInput, float speed) {
    float yawRad = glm::radians(yaw);
    glm::vec3 fwd = glm::normalize(glm::vec3(-std::sin(yawRad), 0.0f, -std::cos(yawRad)));
    glm::vec3 right = glm::normalize(glm::cross(fwd, glm::vec3(0.0f, 1.0f, 0.0f)));
    target += (fwd * forwardInput + right * rightInput) * speed;
}

void Camera::panByScreenDrag(float dragDx, float dragDy) {
    float scale = distance * 0.0022f;
    panHorizontal(dragDy, -dragDx, scale);
}

void Camera::followThirdPerson(const glm::vec3& desiredTarget,
                               float desiredYawDeg,
                               float desiredPitchDeg,
                               float desiredDist,
                               float dt,
                               bool snapImmediate) {
    float clampedPitch = std::clamp(desiredPitchDeg, minPitch, 89.0f);
    float clampedDist  = std::clamp(desiredDist, minDistance, maxDistance);

    if (snapImmediate) {
        target = desiredTarget;
        yaw = desiredYawDeg;
        pitch = clampedPitch;
        distance = clampedDist;
        return;
    }

    float safeDt = std::clamp(dt, 0.0f, 0.05f);
    float tPos = 1.0f - std::exp(-10.0f * safeDt);
    float tAng = 1.0f - std::exp(-7.5f * safeDt);

    target = glm::mix(target, desiredTarget, tPos);
    float yawDiff = std::fmod(desiredYawDeg - yaw + 540.0f, 360.0f) - 180.0f;
    yaw += yawDiff * tAng;
    pitch += (clampedPitch - pitch) * tAng;
    distance += (clampedDist - distance) * tPos;
}

glm::vec3 Camera::getPosition() const {
    float pitchRad = glm::radians(pitch);
    float yawRad = glm::radians(yaw);

    float x = distance * std::cos(pitchRad) * std::sin(yawRad);
    float y = distance * std::sin(pitchRad);
    float z = distance * std::cos(pitchRad) * std::cos(yawRad);

    return target + glm::vec3(x, y, z);
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(getPosition(), target, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::getProjectionMatrix(float aspect) const {
    return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
}

bool Camera::getRay(float screenX, float screenY, int screenW, int screenH, glm::vec3& rayOrigin, glm::vec3& rayDir) const {
    if (screenW <= 0 || screenH <= 0) return false;

    float ndcX = (2.0f * screenX) / static_cast<float>(screenW) - 1.0f;
    float ndcY = 1.0f - (2.0f * screenY) / static_cast<float>(screenH);

    float aspect = static_cast<float>(screenW) / static_cast<float>(screenH);
    glm::mat4 invVP = glm::inverse(getProjectionMatrix(aspect) * getViewMatrix());

    glm::vec4 nearPoint = invVP * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
    glm::vec4 farPoint  = invVP * glm::vec4(ndcX, ndcY,  1.0f, 1.0f);

    if (nearPoint.w == 0.0f || farPoint.w == 0.0f) return false;

    glm::vec3 pNear = glm::vec3(nearPoint) / nearPoint.w;
    glm::vec3 pFar  = glm::vec3(farPoint) / farPoint.w;

    rayDir = glm::normalize(pFar - pNear);
    rayOrigin = pNear;
    return true;
}

bool Camera::castRayToPlane(float screenX, float screenY, int screenW, int screenH, float planeY, glm::vec3& hitPoint) const {
    glm::vec3 rayOrigin, rayDir;
    if (!getRay(screenX, screenY, screenW, screenH, rayOrigin, rayDir)) return false;

    if (std::abs(rayDir.y) < 1e-6f) return false;

    float t = (planeY - rayOrigin.y) / rayDir.y;
    if (t < 0.0f) return false;

    hitPoint = rayOrigin + t * rayDir;
    return true;
}
