#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>
#include <cmath>

/// Represents a 3D oriented block / breakwater obstacle with arbitrary
/// position, rotation in all 3 dimensions (Euler angles), and dimensions (scale X, Y, Z).
struct ObstacleBlock {
    int id = 0;
    std::string name = "Block";
    glm::vec3 position = glm::vec3(0.0f, 0.5f, 0.0f);
    glm::vec3 rotation = glm::vec3(0.0f); // Euler angles in degrees: X (Pitch), Y (Yaw), Z (Roll)
    glm::vec3 scale    = glm::vec3(4.0f, 1.5f, 2.0f); // Dimensions (Width X, Height Y, Depth Z)
    glm::vec3 color    = glm::vec3(0.52f, 0.56f, 0.62f); // Concrete / granite color
    bool enabled       = true;

    /// Compute full 4x4 Model Transformation Matrix
    glm::mat4 getModelMatrix() const {
        glm::mat4 m(1.0f);
        m = glm::translate(m, position);
        m = glm::rotate(m, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
        m = glm::scale(m, scale);
        return m;
    }

    /// Compute normal matrix for proper 3D lighting with rotation and non-uniform scaling
    glm::mat3 getNormalMatrix() const {
        return glm::transpose(glm::inverse(glm::mat3(getModelMatrix())));
    }

    /// Exact collision test: checks if a 3D world position is inside this block's Oriented Bounding Box
    bool containsPoint(const glm::vec3& worldPos) const {
        if (!enabled) return false;
        glm::mat4 invM = glm::inverse(getModelMatrix());
        glm::vec4 localPos = invM * glm::vec4(worldPos, 1.0f);
        return (std::abs(localPos.x) <= 0.5f &&
                std::abs(localPos.y) <= 0.5f &&
                std::abs(localPos.z) <= 0.5f);
    }

    /// Check if water at (worldX, worldZ) at water level intersects this block's volume
    bool intersectsWater(float worldX, float worldZ, float waterY = 0.0f) const {
        if (!enabled) return false;
        glm::mat4 invM = glm::inverse(getModelMatrix());
        glm::vec4 localPos = invM * glm::vec4(worldX, waterY, worldZ, 1.0f);
        return (std::abs(localPos.x) <= 0.5f &&
                std::abs(localPos.y) <= 0.5f &&
                std::abs(localPos.z) <= 0.5f);
    }

    /// Calculates the vertical world-space span [outMinY, outMaxY] of this block at (worldX, worldZ).
    /// Returns true if a vertical column through (worldX, worldZ) intersects the block, false otherwise.
    bool getVerticalSpan(float worldX, float worldZ, float& outMinY, float& outMaxY) const {
        if (!enabled) return false;
        glm::mat4 invM = glm::inverse(getModelMatrix());
        glm::vec3 p0 = glm::vec3(invM * glm::vec4(worldX, 0.0f, worldZ, 1.0f));
        glm::vec3 dir = glm::vec3(invM * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f));

        float tMin = -1e9f;
        float tMax =  1e9f;

        float p[3] = { p0.x, p0.y, p0.z };
        float d[3] = { dir.x, dir.y, dir.z };

        for (int i = 0; i < 3; ++i) {
            if (std::abs(d[i]) < 1e-6f) {
                if (std::abs(p[i]) > 0.5f) return false;
            } else {
                float invD = 1.0f / d[i];
                float t1 = (-0.5f - p[i]) * invD;
                float t2 = ( 0.5f - p[i]) * invD;
                if (t1 > t2) std::swap(t1, t2);
                tMin = std::max(tMin, t1);
                tMax = std::min(tMax, t2);
                if (tMin > tMax) return false;
            }
        }

        outMinY = tMin;
        outMaxY = tMax;
        return true;
    }

    /// Ray-OBB intersection test in world space. Returns true if ray hits and sets outT >= 0.
    bool intersectRay(const glm::vec3& rayOrigin, const glm::vec3& rayDir, float& outT) const {
        if (!enabled) return false;
        glm::mat4 invM = glm::inverse(getModelMatrix());
        glm::vec3 localOrigin = glm::vec3(invM * glm::vec4(rayOrigin, 1.0f));
        glm::vec3 localDir    = glm::vec3(invM * glm::vec4(rayDir, 0.0f));

        float tMin = -1e9f;
        float tMax =  1e9f;
        const float p[3] = { localOrigin.x, localOrigin.y, localOrigin.z };
        const float d[3] = { localDir.x, localDir.y, localDir.z };

        for (int i = 0; i < 3; ++i) {
            if (std::abs(d[i]) < 1e-6f) {
                if (std::abs(p[i]) > 0.5f) return false;
            } else {
                float invD = 1.0f / d[i];
                float t1 = (-0.5f - p[i]) * invD;
                float t2 = ( 0.5f - p[i]) * invD;
                if (t1 > t2) std::swap(t1, t2);
                tMin = std::max(tMin, t1);
                tMax = std::min(tMax, t2);
                if (tMin > tMax) return false;
            }
        }

        if (tMax < 0.0f) return false;
        outT = (tMin >= 0.0f) ? tMin : tMax;
        return true;
    }
};
