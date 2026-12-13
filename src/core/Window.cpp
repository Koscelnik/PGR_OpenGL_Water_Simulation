#include "core/Window.h"
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdio>

static void glfwErrorCallback(int error, const char* description) {
    fprintf(stderr, "[GLFW Error %d] %s\n", error, description ? description : "Unknown");
    fflush(stderr);
}

bool Window::init(int w, int h, const char* title) {
    glfwSetErrorCallback(glfwErrorCallback);

    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        fflush(stderr);
        return false;
    }

    if (GLFWmonitor* mon = glfwGetPrimaryMonitor()) {
        int wx = 0, wy = 0, ww = 0, wh = 0;
        glfwGetMonitorWorkarea(mon, &wx, &wy, &ww, &wh);
        if (ww > 200 && wh > 200) {
            w = std::min(w, ww - 40);
            h = std::min(h, wh - 80);
        }
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    window = glfwCreateWindow(w, h, title, nullptr, nullptr);
    if (!window) {
        fprintf(stderr, "4x MSAA window creation failed; retrying without MSAA...\n");
        fflush(stderr);
        glfwWindowHint(GLFW_SAMPLES, 0);
        window = glfwCreateWindow(w, h, title, nullptr, nullptr);
    }
    if (!window) {
        fprintf(stderr, "Failed to create GLFW window (OpenGL 4.1 Core required)\n");
        fflush(stderr);
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(0); // VSync off for benchmarking

    int version = gladLoadGL(glfwGetProcAddress);
    if (!version) {
        fprintf(stderr, "Failed to initialize GLAD\n");
        fflush(stderr);
        return false;
    }

    width = w;
    height = h;

    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const char* glVer = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    const char* glRen = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    printf("OpenGL %s\n", glVer ? glVer : "<unknown>");
    printf("Renderer: %s\n", glRen ? glRen : "<unknown>");
    fflush(stdout);

    return true;
}

void Window::destroy() {
    if (window) {
        glfwDestroyWindow(window);
        window = nullptr;
    }
    glfwTerminate();
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(window);
}

void Window::pollEvents() {
    glfwPollEvents();
}

void Window::swapBuffers() {
    glfwSwapBuffers(window);
}

bool Window::isKeyPressed(int key) const {
    return glfwGetKey(window, key) == GLFW_PRESS;
}

bool Window::isMouseButtonPressed(int button) const {
    return glfwGetMouseButton(window, button) == GLFW_PRESS;
}

void Window::getMousePosition(double& x, double& y) const {
    glfwGetCursorPos(window, &x, &y);
}

void Window::setVSync(bool enabled) {
    vsyncEnabled = enabled;
    glfwSwapInterval(enabled ? 1 : 0);
}

void Window::framebufferSizeCallback(GLFWwindow* win, int w, int h) {
    Window* self = static_cast<Window*>(glfwGetWindowUserPointer(win));
    if (self) {
        self->width = w;
        self->height = h;
        glViewport(0, 0, w, h);
    }
}
