#pragma once
#include <glad/gl.h>
#include <vector>

/// OpenGL mesh for the water heightfield grid.
/// Manages VAO/VBO/EBO and vertex data updates.
class WaterMesh {
public:
    void init(int gridW, int gridH, float spacing);
    void updateHeights(const std::vector<float>& heights);
    void draw() const;
    void destroy();

    int getGridWidth() const { return gridW; }
    int getGridHeight() const { return gridH; }
    int getVertexCount() const { return gridW * gridH; }
    int getTriangleCount() const { return (gridW - 1) * (gridH - 1) * 2; }

private:
    void computeNormals();
    void buildIndices();
    void uploadToGPU();

    GLuint vao = 0, vbo = 0, ebo = 0;
    int gridW = 0, gridH = 0;
    float spacing = 1.0f;

    // Per-vertex layout: position(3) + normal(3) = 6 floats
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
};
