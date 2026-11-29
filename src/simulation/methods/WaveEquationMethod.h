#pragma once
#include "simulation/IWaterMethod.h"
#include <vector>
#include <cstdint>

/// Clean, robust 2D Wave Equation water simulation method.
/// Solves the wave equation with Neumann boundary conditions against
/// the grid edges and placed 3D obstacle blocks using stable double buffering.
class WaveEquationMethod : public IWaterMethod {
public:
    const char* getName() const override { return "2D Wave Equation (Interactive)"; }

    void init(int gridW, int gridH, float spacing) override;
    void update(float dt, float totalTime) override;
    const std::vector<float>& getHeightMap() const override { return heights; }
    void renderUI() override;
    void reset() override;

    void addDisturbance(float worldX, float worldZ, float radius, float strength) override;
    void setObstacleMask(const std::vector<uint8_t>& mask) override;
    void shiftGrid(int dxCells, int dzCells) override;
    void setAbsorbingBorder(bool enabled) override { absorbingBorder = enabled; }

private:
    void stepSimulation(float dt);
    int toIndex(int x, int z) const { return z * gridW + x; }

    int gridW = 128;
    int gridH = 128;
    float spacing = 0.5f;

    std::vector<float> heights;
    std::vector<float> newHeights; // Double buffer for numerical stability
    std::vector<float> velocities;
    std::vector<float> shiftScratchH;
    std::vector<float> shiftScratchV;
    std::vector<uint8_t> obstacles; // 0 = water, 1 = obstacle block

    // Physical parameters
    float waveSpeed = 8.0f;  // Wave propagation speed (c)
    float damping = 0.5f;    // Damping coefficient (dissipation per second)
    bool paused = false;
    bool absorbingBorder = false;
};
