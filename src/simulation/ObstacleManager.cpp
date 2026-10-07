#include "simulation/ObstacleManager.h"
#include <algorithm>

void ObstacleManager::init() {
    clear();
    createAngledJettyPreset();
}

ObstacleBlock& ObstacleManager::addBlock(const glm::vec3& pos, const glm::vec3& size, const glm::vec3& rot) {
    ObstacleBlock b;
    b.id = nextId++;
    b.name = "Block " + std::to_string(b.id);
    b.position = pos;
    b.scale = size;
    b.rotation = rot;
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
                                     int gridW, int gridH, float spacing, float waterY) {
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

    for (int z = 0; z < gridH; ++z) {
        float worldZ = z * spacing - halfH;
        for (int x = 0; x < gridW; ++x) {
            float worldX = x * spacing - halfW;
            int idx = z * gridW + x;

            bool blocked = false;
            for (const auto& block : blocks) {
                if (!block.enabled) continue;
                float minY, maxY;
                if (block.getVerticalSpan(worldX, worldZ, minY, maxY)) {
                    // A solid block penetrates and blocks the water surface ONLY if:
                    // its bottom is below water and its top is above water!
                    // If the block is lifted in the air (minY > 0), water passes underneath.
                    // If the block is fully submerged (maxY < 0), water passes overhead.
                    if (minY <= waterY + 0.05f && maxY >= waterY - 0.05f) {
                        blocked = true;
                        break;
                    }
                }
            }

            if (blocked) {
                obstacleGrid[idx] = 1;
                cachedCellCount++;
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
