#include "core/Application.h"
#include <cstdio>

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
