#pragma once
#include <chrono>

class Timer {
public:
    void start();
    void update();

    float getDeltaTime() const { return deltaTime; }
    float getTotalTime() const { return totalTime; }
    float getFPS() const { return fps; }

private:
    using Clock = std::chrono::high_resolution_clock;
    using TimePoint = Clock::time_point;

    TimePoint startTime;
    TimePoint lastFrame;
    float deltaTime = 0.0f;
    float totalTime = 0.0f;
    float fps = 0.0f;
    int frameCount = 0;
    float fpsAccumulator = 0.0f;
};
