#pragma once
#include <glm/glm.hpp>

class Camera {
public:
    void init(float distance, float pitch, float yaw, glm::vec3 target);
    void update(float scrollDelta, float dragDx, float dragDy, bool dragging);
    void panHorizontal(float forwardInput, float rightInput, float speed);
    void panByScreenDrag(float dragDx, float dragDy);
    void followThirdPerson(const glm::vec3& desiredTarget,
                           float desiredYawDeg,
                           float desiredPitchDeg,
                           float desiredDist,
                           float dt,
                           bool snapImmediate = false);

    glm::mat4 getViewMatrix() const;
    glm::mat4 getProjectionMatrix(float aspect) const;
    glm::vec3 getPosition() const;
    glm::vec3 getTarget() const { return target; }
    float     getDistance() const { return distance; }
    float     getYaw() const { return yaw; }
    float     getPitch() const { return pitch; }
    void      setTarget(const glm::vec3& t) { target = t; }

    bool getRay(float screenX, float screenY, int screenW, int screenH, glm::vec3& rayOrigin, glm::vec3& rayDir) const;
    bool castRayToPlane(float screenX, float screenY, int screenW, int screenH, float planeY, glm::vec3& hitPoint) const;

    // Public params (editable from UI)
    float fov = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 500.0f;
    float sensitivity = 0.3f;
    float zoomSpeed = 2.0f;
    float minDistance = 1.0f;
    float maxDistance = 200.0f;
    float minPitch = 5.0f;

private:
    float distance = 30.0f;
    float pitch = 35.0f;
    float yaw = 45.0f;
    glm::vec3 target = glm::vec3(0.0f);
};
