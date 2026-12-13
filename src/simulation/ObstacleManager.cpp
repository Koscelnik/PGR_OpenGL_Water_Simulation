#include "simulation/ObstacleManager.h"
#include <algorithm>
#include <cmath>

void ObstacleManager::init() {
    clear();
    createAngledJettyPreset();
}

ObstacleBlock& ObstacleManager::addBlock(const glm::vec3& pos, const glm::vec3& size, const glm::vec3& rot, const glm::vec3& color) {
    ObstacleBlock b;
    b.id = nextId++;
    b.name = "Block " + std::to_string(b.id);
    b.position = pos;
    b.scale = size;
    b.rotation = rot;
    b.color = color;
    blocks.push_back(b);
    selectedIdx = static_cast<int>(blocks.size()) - 1;
    dirty = true;
    return blocks.back();
}

void ObstacleManager::removeBlock(int index) {
    if (index >= 0 && index < static_cast<int>(blocks.size())) {
        blocks.erase(blocks.begin() + index);
        if (selectedIdx >= static_cast<int>(blocks.size())) {
            selectedIdx = static_cast<int>(blocks.size()) - 1;
        }
        dirty = true;
    }
}

void ObstacleManager::duplicateBlock(int index) {
    if (index >= 0 && index < static_cast<int>(blocks.size())) {
        ObstacleBlock copy = blocks[index];
        copy.id = nextId++;
        copy.name = "Block " + std::to_string(copy.id);
        copy.position += glm::vec3(copy.scale.x * 0.5f, 0.0f, copy.scale.z * 0.5f);
        blocks.push_back(copy);
        selectedIdx = static_cast<int>(blocks.size()) - 1;
        dirty = true;
    }
}

void ObstacleManager::clear() {
    blocks.clear();
    selectedIdx = -1;
    dirty = true;
    cachedCellCount = 0;
}

int ObstacleManager::pickBlock(const glm::vec3& rayOrigin, const glm::vec3& rayDir) const {
    int closestIdx = -1;
    float closestT = 1e9f;
    for (int i = 0; i < static_cast<int>(blocks.size()); ++i) {
        float t = 0.0f;
        if (blocks[i].intersectRay(rayOrigin, rayDir, t) && t < closestT) {
            closestT = t;
            closestIdx = i;
        }
    }
    return closestIdx;
}

void ObstacleManager::setSelectedBlockIndex(int idx) {
    if (idx >= 0 && idx < static_cast<int>(blocks.size())) {
        selectedIdx = idx;
    } else {
        selectedIdx = -1;
    }
}

ObstacleBlock* ObstacleManager::getSelectedBlock() {
    if (selectedIdx >= 0 && selectedIdx < static_cast<int>(blocks.size())) {
        return &blocks[selectedIdx];
    }
    return nullptr;
}

bool ObstacleManager::rasterizeToGrid(std::vector<uint8_t>& obstacleGrid,
                                     int gridW, int gridH, float spacing, float waterY,
                                     float centerX, float centerZ) {
    int total = gridW * gridH;
    if (static_cast<int>(obstacleGrid.size()) != total) {
        obstacleGrid.assign(total, 0);
        dirty = true;
    }

    if (!dirty) return false;

    std::fill(obstacleGrid.begin(), obstacleGrid.end(), static_cast<uint8_t>(0));
    cachedCellCount = 0;

    if (blocks.empty()) {
        dirty = false;
        return true;
    }

    float halfW = (gridW - 1) * spacing * 0.5f;
    float halfH = (gridH - 1) * spacing * 0.5f;
    const float invSpacing = 1.0f / std::max(spacing, 1e-5f);

    for (const auto& block : blocks) {
        if (!block.enabled) continue;

        const glm::mat4 model = block.getModelMatrix();
        const glm::mat4 invM = glm::inverse(model);
        const glm::vec3 rayDirLocal(invM[1]); // invM * vec4(0, 1, 0, 0)

        // Compute tight world-space AABB from the 8 OBB corners
        float minX =  1e9f, maxX = -1e9f;
        float minY =  1e9f, maxY = -1e9f;
        float minZ =  1e9f, maxZ = -1e9f;
        for (int cz = -1; cz <= 1; cz += 2) {
            for (int cy = -1; cy <= 1; cy += 2) {
                for (int cx = -1; cx <= 1; cx += 2) {
                    glm::vec3 wc = glm::vec3(model * glm::vec4(0.5f * cx, 0.5f * cy, 0.5f * cz, 1.0f));
                    minX = std::min(minX, wc.x); maxX = std::max(maxX, wc.x);
                    minY = std::min(minY, wc.y); maxY = std::max(maxY, wc.y);
                    minZ = std::min(minZ, wc.z); maxZ = std::max(maxZ, wc.z);
                }
            }
        }

        // Skip blocks completely above or below the water plane
        if (maxY < waterY - 0.05f || minY > waterY + 0.05f) continue;

        int minGX = std::max(0, static_cast<int>(std::floor((minX - centerX + halfW) * invSpacing)));
        int maxGX = std::min(gridW - 1, static_cast<int>(std::ceil((maxX - centerX + halfW) * invSpacing)));
        int minGZ = std::max(0, static_cast<int>(std::floor((minZ - centerZ + halfH) * invSpacing)));
        int maxGZ = std::min(gridH - 1, static_cast<int>(std::ceil((maxZ - centerZ + halfH) * invSpacing)));

        if (minGX > maxGX || minGZ > maxGZ) continue;

        for (int z = minGZ; z <= maxGZ; ++z) {
            float worldZ = z * spacing - halfH + centerZ;
            for (int x = minGX; x <= maxGX; ++x) {
                int idx = z * gridW + x;
                if (obstacleGrid[idx]) continue;

                float worldX = x * spacing - halfW + centerX;
                glm::vec3 p0 = glm::vec3(invM * glm::vec4(worldX, 0.0f, worldZ, 1.0f));

                float tMin = -1e9f;
                float tMax =  1e9f;
                const float p[3] = { p0.x, p0.y, p0.z };
                const float d[3] = { rayDirLocal.x, rayDirLocal.y, rayDirLocal.z };
                bool hit = true;

                for (int i = 0; i < 3; ++i) {
                    if (std::abs(d[i]) < 1e-6f) {
                        if (std::abs(p[i]) > 0.5f) {
                            hit = false;
                            break;
                        }
                    } else {
                        float invD = 1.0f / d[i];
                        float t1 = (-0.5f - p[i]) * invD;
                        float t2 = ( 0.5f - p[i]) * invD;
                        if (t1 > t2) std::swap(t1, t2);
                        tMin = std::max(tMin, t1);
                        tMax = std::min(tMax, t2);
                        if (tMin > tMax) {
                            hit = false;
                            break;
                        }
                    }
                }

                if (hit && tMin <= waterY + 0.05f && tMax >= waterY - 0.05f) {
                    obstacleGrid[idx] = 1;
                    cachedCellCount++;
                }
            }
        }
    }

    dirty = false;
    return true;
}

void ObstacleManager::createAngledJettyPreset() {
    clear();
    addBlock(glm::vec3(-4.0f, 0.6f, -2.0f), glm::vec3(12.0f, 1.8f, 2.5f), glm::vec3(0.0f, 25.0f, 0.0f));
    addBlock(glm::vec3(4.0f, 0.6f, 3.0f), glm::vec3(8.0f, 1.8f, 2.5f), glm::vec3(0.0f, -40.0f, 0.0f));
    dirty = true;
}

void ObstacleManager::createHarborPreset() {
    clear();
    addBlock(glm::vec3(-8.0f, 0.6f, 0.0f), glm::vec3(10.0f, 1.8f, 2.5f), glm::vec3(0.0f, 0.0f, 0.0f));
    addBlock(glm::vec3(8.0f, 0.6f, 0.0f), glm::vec3(10.0f, 1.8f, 2.5f), glm::vec3(0.0f, 0.0f, 0.0f));
    addBlock(glm::vec3(13.0f, 0.6f, 5.0f), glm::vec3(2.5f, 1.8f, 10.0f), glm::vec3(0.0f, 0.0f, 0.0f));
    dirty = true;
}

void ObstacleManager::createIslandPreset() {
    clear();
    addBlock(glm::vec3(0.0f, 0.5f, 0.0f), glm::vec3(8.0f, 2.0f, 8.0f), glm::vec3(0.0f, 45.0f, 0.0f));
    dirty = true;
}
