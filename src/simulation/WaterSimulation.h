#pragma once
#include "simulation/IWaterMethod.h"
#include <glm/glm.hpp>
#include <memory>
#include <vector>
#include <cstdint>

/// Central simulation manager. Owns registered methods and delegates
/// simulation updates and UI rendering to the currently selected method.
class WaterSimulation {
public:
    template<typename T, typename... Args>
    void registerMethod(Args&&... args) {
        methods.push_back(std::make_unique<T>(std::forward<Args>(args)...));
    }

    void init(int gridW, int gridH, float spacing);
    void update(float dt, float totalTime);
    void renderUI();
    void setMethod(int index);
    void resize(int gridW, int gridH, float spacing);

    int getCurrentMethodIndex() const { return currentMethod; }
    int getMethodCount() const { return static_cast<int>(methods.size()); }
    const char* getMethodName(int i) const { return methods[i]->getName(); }
    IWaterMethod* getCurrentMethod() { return methods.empty() ? nullptr : methods[currentMethod].get(); }

    int getGridWidth() const { return gridW; }
    int getGridHeight() const { return gridH; }
    float getSpacing() const { return spacing; }
    const std::vector<float>& getHeightMap() const;

    void addDisturbance(float worldX, float worldZ, float radius, float strength);
    void setObstacleMask(const std::vector<uint8_t>& mask);
    void setObstacleData(const std::vector<uint8_t>& mask, const std::vector<float>& heights);
    void shiftGrid(int dxCells, int dzCells);
    void setAbsorbingBorder(bool enabled);

    void setGridCenter(const glm::vec2& center) { gridCenter = center; }
    glm::vec2 getGridCenter() const { return gridCenter; }
    float sampleHeightAt(float worldX, float worldZ) const;

    bool worldToGrid(float worldX, float worldZ, int& gx, int& gz) const;
    void gridToWorld(int gx, int gz, float& worldX, float& worldZ) const;

private:
    std::vector<std::unique_ptr<IWaterMethod>> methods;
    int currentMethod = 0;
    int gridW = 128, gridH = 128;
    float spacing = 0.5f;
    glm::vec2 gridCenter{0.0f};
    std::vector<float> emptyMap;
    std::vector<uint8_t> cachedObstacleMask;
    std::vector<float> cachedObstacleHeights;
};
