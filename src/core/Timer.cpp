#include "core/Timer.h"

void Timer::start() {
    startTime = Clock::now();
    lastFrame = startTime;
}

void Timer::update() {
    auto now = Clock::now();
    deltaTime = std::chrono::duration<float>(now - lastFrame).count();
    totalTime = std::chrono::duration<float>(now - startTime).count();
    lastFrame = now;

    frameCount++;
    fpsAccumulator += deltaTime;
    if (fpsAccumulator >= 0.5f) {
        fps = frameCount / fpsAccumulator;
        frameCount = 0;
        fpsAccumulator = 0.0f;
    }
}
