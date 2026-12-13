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
        fprintf(stderr, "\nFailed to initialize application.\n");
        fprintf(stderr, "Hints:\n");
        fprintf(stderr, "  1. Ensure the 'shaders/' folder is in the same folder as WaterSim.exe.\n");
        fprintf(stderr, "  2. Ensure your GPU drivers support OpenGL 4.1 Core.\n");
        fprintf(stderr, "\nPress Enter to exit...\n");
        fflush(stderr);
        getchar();
        return -1;
    }

    app.run();
    app.shutdown();

    return 0;
}
