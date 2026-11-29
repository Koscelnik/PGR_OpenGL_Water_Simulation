#include "simulation/WaterSimulation.h"
#include <imgui.h>
#include <algorithm>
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
        methods[currentMethod]->addDisturbance(worldX - gridCenter.x, worldZ - gridCenter.y, radius, strength);
    }
}

void WaterSimulation::shiftGrid(int dxCells, int dzCells) {
    for (auto& m : methods) {
        m->shiftGrid(dxCells, dzCells);
    }
}

void WaterSimulation::setAbsorbingBorder(bool enabled) {
    for (auto& m : methods) {
        m->setAbsorbingBorder(enabled);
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
    float localX = (worldX - gridCenter.x + halfW) / spacing;
    float localZ = (worldZ - gridCenter.y + halfH) / spacing;

    gx = static_cast<int>(std::round(localX));
    gz = static_cast<int>(std::round(localZ));

    return (gx >= 0 && gx < gridW && gz >= 0 && gz < gridH);
}

void WaterSimulation::gridToWorld(int gx, int gz, float& worldX, float& worldZ) const {
    float halfW = (gridW - 1) * spacing * 0.5f;
    float halfH = (gridH - 1) * spacing * 0.5f;
    worldX = gx * spacing - halfW + gridCenter.x;
    worldZ = gz * spacing - halfH + gridCenter.y;
}

float WaterSimulation::sampleHeightAt(float worldX, float worldZ) const {
    const auto& map = getHeightMap();
    if (gridW <= 1 || gridH <= 1 || static_cast<int>(map.size()) != gridW * gridH) {
        return 0.0f;
    }

    float halfW = (gridW - 1) * spacing * 0.5f;
    float halfH = (gridH - 1) * spacing * 0.5f;
    float fx = (worldX - gridCenter.x + halfW) / spacing;
    float fz = (worldZ - gridCenter.y + halfH) / spacing;

    if (fx < 0.0f || fz < 0.0f ||
        fx > static_cast<float>(gridW - 1) || fz > static_cast<float>(gridH - 1)) {
        return 0.0f;
    }

    int x0 = std::clamp(static_cast<int>(std::floor(fx)), 0, gridW - 2);
    int z0 = std::clamp(static_cast<int>(std::floor(fz)), 0, gridH - 2);
    float tx = fx - static_cast<float>(x0);
    float tz = fz - static_cast<float>(z0);

    float h00 = map[z0 * gridW + x0];
    float h10 = map[z0 * gridW + (x0 + 1)];
    float h01 = map[(z0 + 1) * gridW + x0];
    float h11 = map[(z0 + 1) * gridW + (x0 + 1)];

    float hx0 = h00 + (h10 - h00) * tx;
    float hx1 = h01 + (h11 - h01) * tx;
    return hx0 + (hx1 - hx0) * tz;
}
