#include "debug/Profiler.h"

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#include <unistd.h>
#endif

Profiler& Profiler::instance() {
    static Profiler p;
    return p;
}

void Profiler::beginFrame() {
    frameStart = Clock::now();
}

void Profiler::endFrame() {
    auto now = Clock::now();
    frameTimeMs = std::chrono::duration<float, std::milli>(now - frameStart).count();

    frameTimeHistory[frameTimeHistoryIdx] = frameTimeMs;
    frameTimeHistoryIdx = (frameTimeHistoryIdx + 1) % HISTORY_SIZE;

    frameCount++;
    fpsAccumulator += frameTimeMs * 0.001f;
    if (fpsAccumulator >= 0.5f) {
        fps = frameCount / fpsAccumulator;
        frameCount = 0;
        fpsAccumulator = 0.0f;
    }
}

void Profiler::beginSection(const std::string& name) {
    cpuStarts[name] = Clock::now();
}

void Profiler::endSection(const std::string& name) {
    auto now = Clock::now();
    auto it = cpuStarts.find(name);
    if (it != cpuStarts.end()) {
        float ms = std::chrono::duration<float, std::milli>(now - it->second).count();
        auto& section = sections[name];
        section.name = name;
        section.cpuTimeMs = ms;
        section.pushHistory(ms);
    }
}

float Profiler::getMemoryUsageMB() const {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return static_cast<float>(pmc.WorkingSetSize) / (1024.0f * 1024.0f);
    }
#else
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        // ru_maxrss is in kilobytes on Linux
        return static_cast<float>(usage.ru_maxrss) / 1024.0f;
    }
#endif
    return 0.0f;
}
