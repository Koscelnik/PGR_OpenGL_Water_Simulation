#pragma once
#include <string>
#include <map>
#include <array>
#include <chrono>

struct ProfileSection {
    std::string name;
    float cpuTimeMs = 0.0f;

    static constexpr int HISTORY_SIZE = 120;
    std::array<float, HISTORY_SIZE> history{};
    int historyIdx = 0;

    void pushHistory(float value) {
        history[historyIdx] = value;
        historyIdx = (historyIdx + 1) % HISTORY_SIZE;
    }
};

class Profiler {
public:
    static Profiler& instance();

    void beginFrame();
    void endFrame();
    void beginSection(const std::string& name);
    void endSection(const std::string& name);

    float getFPS() const { return fps; }
    float getFrameTimeMs() const { return frameTimeMs; }
    float getMemoryUsageMB() const;

    const std::map<std::string, ProfileSection>& getSections() const { return sections; }

    static constexpr int HISTORY_SIZE = 120;
    const std::array<float, HISTORY_SIZE>& getFrameTimeHistory() const { return frameTimeHistory; }
    int getFrameTimeHistoryIdx() const { return frameTimeHistoryIdx; }

private:
    Profiler() = default;

    using Clock     = std::chrono::high_resolution_clock;
    using TimePoint = Clock::time_point;

    std::map<std::string, ProfileSection> sections;
    std::map<std::string, TimePoint> cpuStarts;

    TimePoint frameStart;
    float fps = 0.0f;
    float frameTimeMs = 0.0f;
    int   frameCount = 0;
    float fpsAccumulator = 0.0f;

    std::array<float, HISTORY_SIZE> frameTimeHistory{};
    int frameTimeHistoryIdx = 0;
};
