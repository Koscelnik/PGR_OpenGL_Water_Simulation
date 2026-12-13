#pragma once
#include "simulation/ObstacleBlock.h"
#include <vector>
#include <cstdint>

/// Manages the collection of 3D obstacle blocks, selection, and
/// rasterizes them into a 2D grid mask for water simulation collision.
class ObstacleManager {
public:
    void init();

    ObstacleBlock& addBlock(const glm::vec3& pos = glm::vec3(0.0f, 0.5f, 0.0f),
                            const glm::vec3& size = glm::vec3(6.0f, 1.8f, 2.0f),
                            const glm::vec3& rot = glm::vec3(0.0f),
                            const glm::vec3& color = glm::vec3(0.52f, 0.56f, 0.62f));
    void removeBlock(int index);
    void duplicateBlock(int index);
    void clear();

    int pickBlock(const glm::vec3& rayOrigin, const glm::vec3& rayDir) const;

    const std::vector<ObstacleBlock>& getBlocks() const { return blocks; }
    std::vector<ObstacleBlock>& getBlocks() { return blocks; }
    int getBlockCount() const { return static_cast<int>(blocks.size()); }

    int getSelectedBlockIndex() const { return selectedIdx; }
    void setSelectedBlockIndex(int idx);
    ObstacleBlock* getSelectedBlock();

    /// Rasterizes all active 3D blocks onto a 2D water grid mask (1 = solid obstacle, 0 = water)
    bool rasterizeToGrid(std::vector<uint8_t>& obstacleGrid,
                         int gridW, int gridH, float spacing, float waterY = 0.0f,
                         float centerX = 0.0f, float centerZ = 0.0f);

    bool isDirty() const { return dirty; }
    void markDirty() { dirty = true; }
    int getObstacleCellCount() const { return cachedCellCount; }

    // Presets
    void createHarborPreset();
    void createAngledJettyPreset();
    void createIslandPreset();

private:
    std::vector<ObstacleBlock> blocks;
    int selectedIdx = -1;
    int nextId = 1;
    bool dirty = true;
    int cachedCellCount = 0;
};
