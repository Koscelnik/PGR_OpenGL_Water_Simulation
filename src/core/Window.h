#pragma once

struct GLFWwindow;

class Window {
public:
    bool init(int width, int height, const char* title);
    void destroy();

    bool shouldClose() const;
    void pollEvents();
    void swapBuffers();

    GLFWwindow* getHandle() const { return window; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    float getAspect() const { return static_cast<float>(width) / static_cast<float>(height > 0 ? height : 1); }

    bool isKeyPressed(int key) const;
    bool isMouseButtonPressed(int button) const;
    void getMousePosition(double& x, double& y) const;

    void setVSync(bool enabled);
    bool isVSync() const { return vsyncEnabled; }

private:
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);

    GLFWwindow* window = nullptr;
    int width = 0;
    int height = 0;
    bool vsyncEnabled = false;
};
