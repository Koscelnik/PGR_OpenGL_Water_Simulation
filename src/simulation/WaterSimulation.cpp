#include "simulation/WaterSimulation.h"
#include <imgui.h>
#include <cmath>

void WaterSimulation::init(int w, int h, float sp) {
    gridW = w;
    gridH = h;
    spacing = sp;
    emptyMap.assign(w * h, 0.0f);

    for (auto& m : methods) {
        m->init(gridW, gridH, spacing);
        if (!cachedObstacleMask.empty()) {
            m->setObstacleMask(cachedObstacleMask);
        }
    }
}

void WaterSimulation::update(float dt, float totalTime) {
    if (!methods.empty() && currentMethod >= 0 && currentMethod < static_cast<int>(methods.size())) {
        methods[currentMethod]->update(dt, totalTime);
    }
}

void WaterSimulation::setMethod(int index) {
    if (index >= 0 && index < static_cast<int>(methods.size())) {
        currentMethod = index;
        if (!cachedObstacleMask.empty()) {
            methods[currentMethod]->setObstacleMask(cachedObstacleMask);
        }
    }
}

void WaterSimulation::resize(int w, int h, float sp) {
    gridW = w;
    gridH = h;
    spacing = sp;
    emptyMap.assign(w * h, 0.0f);

    for (auto& m : methods) {
        m->init(gridW, gridH, spacing);
        if (!cachedObstacleMask.empty()) {
            m->setObstacleMask(cachedObstacleMask);
        }
    }
}

void WaterSimulation::renderUI() {
    if (!methods.empty() && currentMethod >= 0 && currentMethod < static_cast<int>(methods.size())) {
        methods[currentMethod]->renderUI();
    } else {
        ImGui::TextDisabled("No simulation method active.");
    }
}

const std::vector<float>& WaterSimulation::getHeightMap() const {
    if (!methods.empty() && currentMethod >= 0 && currentMethod < static_cast<int>(methods.size())) {
        return methods[currentMethod]->getHeightMap();
    }
    return emptyMap;
}

void WaterSimulation::addDisturbance(float worldX, float worldZ, float radius, float strength) {
    if (!methods.empty() && currentMethod >= 0 && currentMethod < static_cast<int>(methods.size())) {
        methods[currentMethod]->addDisturbance(worldX, worldZ, radius, strength);
    }
}

void WaterSimulation::setObstacleMask(const std::vector<uint8_t>& mask) {
    cachedObstacleMask = mask;
    for (auto& m : methods) {
        m->setObstacleMask(mask);
    }
}

void WaterSimulation::setObstacleData(const std::vector<uint8_t>& mask, const std::vector<float>& heights) {
    cachedObstacleMask = mask;
    cachedObstacleHeights = heights;
    for (auto& m : methods) {
        m->setObstacleData(mask, heights);
    }
}

bool WaterSimulation::worldToGrid(float worldX, float worldZ, int& gx, int& gz) const {
    float halfW = (gridW - 1) * spacing * 0.5f;
    float halfH = (gridH - 1) * spacing * 0.5f;
    float localX = (worldX + halfW) / spacing;
    float localZ = (worldZ + halfH) / spacing;

    gx = static_cast<int>(std::round(localX));
    gz = static_cast<int>(std::round(localZ));

    return (gx >= 0 && gx < gridW && gz >= 0 && gz < gridH);
}

void WaterSimulation::gridToWorld(int gx, int gz, float& worldX, float& worldZ) const {
    float halfW = (gridW - 1) * spacing * 0.5f;
    float halfH = (gridH - 1) * spacing * 0.5f;
    worldX = gx * spacing - halfW;
    worldZ = gz * spacing - halfH;
}
