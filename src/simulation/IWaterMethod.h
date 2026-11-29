#pragma once
#include <vector>
#include <cstdint>

/// Abstract interface for water simulation methods.
/// 
/// To add a new water simulation method:
///   1. Create a class inheriting from IWaterMethod (see WaveEquationMethod as reference).
///   2. Implement all pure virtual methods:
///        - getName(): Display name for the UI selector
///        - init(gridW, gridH, spacing): Allocate/resize grid data
///        - update(dt, totalTime): Step your physical simulation
///        - getHeightMap(): Return a reference to your 1D height array (size = gridW * gridH)
///        - renderUI(): Render your method's ImGui controls
///        - reset(): Reset water heights to initial state (flat/zero)
///   3. Optional virtual methods:
///        - addDisturbance(worldX, worldZ, radius, strength): Mouse click/drag wave generation
///        - setObstacleMask(obstacleMask): Receive 0/1 obstacle boundary mask from 3D blocks
///   4. Register in Application::init():
///        simulation.registerMethod<YourCustomMethod>();
class IWaterMethod {
public:
    virtual ~IWaterMethod() = default;

    /// Display name shown in UI method selector
    virtual const char* getName() const = 0;

    /// Initialize or resize internal buffers for the given grid resolution and spacing
    virtual void init(int gridW, int gridH, float spacing) = 0;

    /// Advance simulation by dt seconds (totalTime is time since start)
    virtual void update(float dt, float totalTime) = 0;

    /// Return the current height map (vector of size gridW * gridH, row-major order: index = z * gridW + x)
    virtual const std::vector<float>& getHeightMap() const = 0;

    /// Render ImGui parameters in the Simulation panel
    virtual void renderUI() = 0;

    /// Reset simulation to initial resting state
    virtual void reset() = 0;

    /// Interactive mouse disturbance (droplet impulse or wave wake)
    virtual void addDisturbance(float worldX, float worldZ, float radius, float strength) {
        (void)worldX; (void)worldZ; (void)radius; (void)strength;
    }

    /// Update obstacle boundary mask (0 = water, 1 = obstacle block)
    virtual void setObstacleMask(const std::vector<uint8_t>& obstacleMask) {
        (void)obstacleMask;
    }

    /// Update obstacle boundary mask and 3D surface topology heights
    virtual void setObstacleData(const std::vector<uint8_t>& obstacleMask,
                                 const std::vector<float>& obstacleHeights) {
        setObstacleMask(obstacleMask);
        (void)obstacleHeights;
    }

    /// Shift simulation grid by integer cell offsets (used when local grid follows camera)
    virtual void shiftGrid(int dxCells, int dzCells) {
        (void)dxCells;
        (void)dzCells;
    }

    /// Enable or disable absorbing sponge boundary (used when overlaid onto infinite ocean)
    virtual void setAbsorbingBorder(bool enabled) {
        (void)enabled;
    }
};
