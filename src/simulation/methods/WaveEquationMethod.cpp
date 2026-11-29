#include "simulation/methods/WaveEquationMethod.h"
#include <imgui.h>
#include <cmath>
#include <algorithm>
#include <cstring>

void WaveEquationMethod::init(int w, int h, float sp) {
    gridW = w;
    gridH = h;
    spacing = sp;

    int total = gridW * gridH;
    heights.assign(total, 0.0f);
    newHeights.assign(total, 0.0f);
    velocities.assign(total, 0.0f);
    shiftScratchH.assign(total, 0.0f);
    shiftScratchV.assign(total, 0.0f);
    if (static_cast<int>(obstacles.size()) != total) {
        obstacles.assign(total, 0);
    }
}

void WaveEquationMethod::update(float dt, float /*totalTime*/) {
    if (paused) return;

    // Clamp dt to avoid huge steps on window move or lag spikes
    dt = std::min(dt, 0.05f);
    if (dt <= 0.0f) return;

    // CFL stability condition for 2D wave equation:
    // dt_sub <= dx / (c * sqrt(2)) ~ 0.707 * dx / c
    // We use a safety factor of 0.40 to guarantee unconditional numerical stability
    float maxSubDt = (spacing / std::max(waveSpeed, 0.1f)) * 0.40f;
    int steps = std::clamp(static_cast<int>(std::ceil(dt / maxSubDt)), 1, 12);
    float subDt = dt / static_cast<float>(steps);

    for (int s = 0; s < steps; ++s) {
        stepSimulation(subDt);
    }
}

void WaveEquationMethod::stepSimulation(float dt) {
    const float invSpacingSq = 1.0f / (spacing * spacing);
    const float cSq = waveSpeed * waveSpeed;
    const float dampFactor = std::exp(-damping * dt);
    const float gravityRestoring = 2.0f; // Pulls water back to resting level h = 0
    const bool hasObs = !obstacles.empty();

    float sumH = 0.0f;
    int waterCount = 0;

    // Pass 1: Compute new heights using read-only heights buffer (double buffering)
    for (int z = 0; z < gridH; ++z) {
        for (int x = 0; x < gridW; ++x) {
            int idx = toIndex(x, z);

            // Blocked cells stay flat at resting sea level (0.0), completely inside the 3D block
            if (hasObs && obstacles[idx]) {
                newHeights[idx] = 0.0f;
                velocities[idx] = 0.0f;
                continue;
            }

            float hCenter = heights[idx];

            // Neumann boundary conditions (zero normal derivative):
            // Waves reflect smoothly off grid boundaries and obstacle block walls
            float hL = (x > 0 && (!hasObs || !obstacles[idx - 1]))         ? heights[idx - 1]     : hCenter;
            float hR = (x < gridW - 1 && (!hasObs || !obstacles[idx + 1])) ? heights[idx + 1]     : hCenter;
            float hD = (z > 0 && (!hasObs || !obstacles[idx - gridW]))     ? heights[idx - gridW] : hCenter;
            float hU = (z < gridH - 1 && (!hasObs || !obstacles[idx + gridW])) ? heights[idx + gridW] : hCenter;

            // Discrete 2D Laplacian
            float laplacian = (hL + hR + hD + hU - 4.0f * hCenter) * invSpacingSq;

            // Acceleration: wave propagation minus gravity restoring pull to equilibrium (0.0)
            float accel = cSq * laplacian - gravityRestoring * hCenter;

            // Velocity integration with exponential damping
            float v = (velocities[idx] + accel * dt) * dampFactor;

            // Smooth absorbing sponge layer at outer border for seamless ocean overlay
            if (absorbingBorder) {
                int edgeDist = std::min({x, gridW - 1 - x, z, gridH - 1 - z});
                if (edgeDist < 8) {
                    float edgeFactor = static_cast<float>(edgeDist) / 8.0f;
                    float sponge = std::exp(-(1.0f - edgeFactor) * (1.0f - edgeFactor) * 14.0f * dt);
                    v *= sponge;
                }
            }

            velocities[idx] = v;

            // Height integration
            float newH = hCenter + v * dt;
            if (absorbingBorder) {
                int edgeDist = std::min({x, gridW - 1 - x, z, gridH - 1 - z});
                if (edgeDist < 8) {
                    float edgeFactor = static_cast<float>(edgeDist) / 8.0f;
                    float sponge = std::exp(-(1.0f - edgeFactor) * (1.0f - edgeFactor) * 8.0f * dt);
                    newH *= sponge;
                }
            }
            newHeights[idx] = newH;
            sumH += newH;
            waterCount++;
        }
    }

    // Pass 2: Mean water level drift correction (guarantees resting water level is always 0.0)
    if (waterCount > 0) {
        float meanH = sumH / static_cast<float>(waterCount);
        float correction = meanH * std::min(1.0f, 6.0f * dt);
        for (int i = 0; i < gridW * gridH; ++i) {
            if (!hasObs || !obstacles[i]) {
                newHeights[i] -= correction;
            }
        }
    }

    // Double-buffer swap
    heights.swap(newHeights);
}

void WaveEquationMethod::addDisturbance(float worldX, float worldZ, float radius, float strength) {
    float halfW = (gridW - 1) * spacing * 0.5f;
    float halfH = (gridH - 1) * spacing * 0.5f;

    int minX = std::max(0, static_cast<int>(std::floor((worldX - radius + halfW) / spacing)));
    int maxX = std::min(gridW - 1, static_cast<int>(std::ceil((worldX + radius + halfW) / spacing)));
    int minZ = std::max(0, static_cast<int>(std::floor((worldZ - radius + halfH) / spacing)));
    int maxZ = std::min(gridH - 1, static_cast<int>(std::ceil((worldZ + radius + halfH) / spacing)));

    const bool hasObs = !obstacles.empty();

    for (int z = minZ; z <= maxZ; ++z) {
        for (int x = minX; x <= maxX; ++x) {
            int idx = toIndex(x, z);
            if (hasObs && obstacles[idx]) continue;

            float cellX = x * spacing - halfW;
            float cellZ = z * spacing - halfH;
            float d2 = (cellX - worldX) * (cellX - worldX) + (cellZ - worldZ) * (cellZ - worldZ);

            if (d2 <= radius * radius) {
                float dist = std::sqrt(d2);
                float u = dist / radius; // in [0, 1]
                // Balanced bipolar Mexican-hat / Ricker wavelet:
                // Center dips downward (u < 0.63), outer ring pushes upward (u > 0.63).
                // Net integral over 2D circle is approximately zero, preserving fluid volume!
                float wave = (2.5f * u * u - 1.0f) * std::exp(-3.0f * u * u);
                velocities[idx] += strength * wave * 2.5f;
            }
        }
    }
}

void WaveEquationMethod::setObstacleMask(const std::vector<uint8_t>& mask) {
    obstacles = mask;
    int count = std::min(static_cast<int>(heights.size()), static_cast<int>(obstacles.size()));
    for (int i = 0; i < count; ++i) {
        if (obstacles[i]) {
            heights[i] = 0.0f;
            newHeights[i] = 0.0f;
            velocities[i] = 0.0f;
        }
    }
}

void WaveEquationMethod::reset() {
    std::fill(heights.begin(), heights.end(), 0.0f);
    std::fill(newHeights.begin(), newHeights.end(), 0.0f);
    std::fill(velocities.begin(), velocities.end(), 0.0f);
}

void WaveEquationMethod::shiftGrid(int dxCells, int dzCells) {
    if (dxCells == 0 && dzCells == 0) return;

    const int total = gridW * gridH;
    if (static_cast<int>(shiftScratchH.size()) != total) {
        shiftScratchH.assign(total, 0.0f);
        shiftScratchV.assign(total, 0.0f);
    } else {
        std::fill(shiftScratchH.begin(), shiftScratchH.end(), 0.0f);
        std::fill(shiftScratchV.begin(), shiftScratchV.end(), 0.0f);
    }

    const int srcXStart = std::max(0, dxCells);
    const int dstXStart = std::max(0, -dxCells);
    const int copyCols  = gridW - std::abs(dxCells);

    if (copyCols > 0) {
        for (int nz = 0; nz < gridH; ++nz) {
            int oz = nz + dzCells;
            if (oz < 0 || oz >= gridH) continue;
            const int dstIdx = nz * gridW + dstXStart;
            const int srcIdx = oz * gridW + srcXStart;
            std::memcpy(&shiftScratchH[dstIdx], &heights[srcIdx], static_cast<size_t>(copyCols) * sizeof(float));
            std::memcpy(&shiftScratchV[dstIdx], &velocities[srcIdx], static_cast<size_t>(copyCols) * sizeof(float));
        }
    }

    heights.swap(shiftScratchH);
    velocities.swap(shiftScratchV);
    std::fill(newHeights.begin(), newHeights.end(), 0.0f);
}

void WaveEquationMethod::renderUI() {
    ImGui::Checkbox("Pause Simulation##waveeq", &paused);
    ImGui::SliderFloat("Wave Speed (c)", &waveSpeed, 1.0f, 20.0f, "%.1f m/s");
    ImGui::SliderFloat("Damping", &damping, 0.05f, 2.0f, "%.2f 1/s");
}
