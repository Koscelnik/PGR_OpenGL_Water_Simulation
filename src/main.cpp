#include "core/Application.h"
#include <cstdio>

#ifdef _WIN32
extern "C" {
    __declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

int main() {
    Application app;

    if (!app.init(1600, 900, "Water Surface Simulation - OpenGL")) {
        fprintf(stderr, "Failed to initialize application.\n");
        return -1;
    }

    app.run();
    app.shutdown();

    return 0;
}
