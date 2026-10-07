#include "simulation/WaterMesh.h"
#include <cmath>

void WaterMesh::init(int w, int h, float sp) {
    gridW = w;
    gridH = h;
    spacing = sp;

    int vertCount = gridW * gridH;
    vertices.resize(vertCount * 6, 0.0f);

    // Initialize XZ positions centered at origin
    float halfW = (gridW - 1) * spacing * 0.5f;
    float halfH = (gridH - 1) * spacing * 0.5f;

    for (int z = 0; z < gridH; ++z) {
        for (int x = 0; x < gridW; ++x) {
            int idx = (z * gridW + x) * 6;
            vertices[idx + 0] = x * spacing - halfW;  // pos.x
            vertices[idx + 1] = 0.0f;                  // pos.y (height)
            vertices[idx + 2] = z * spacing - halfH;  // pos.z
            vertices[idx + 3] = 0.0f;                  // normal.x
            vertices[idx + 4] = 1.0f;                  // normal.y
            vertices[idx + 5] = 0.0f;                  // normal.z
        }
    }

    buildIndices();

    // Create OpenGL buffers
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                 vertices.data(), GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                 indices.data(), GL_STATIC_DRAW);

    // Position (location = 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Normal (location = 1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void WaterMesh::buildIndices() {
    indices.clear();
    indices.reserve((gridW - 1) * (gridH - 1) * 6);

    for (int z = 0; z < gridH - 1; ++z) {
        for (int x = 0; x < gridW - 1; ++x) {
            unsigned int tl = z * gridW + x;
            unsigned int tr = tl + 1;
            unsigned int bl = (z + 1) * gridW + x;
            unsigned int br = bl + 1;

            indices.push_back(tl);
            indices.push_back(bl);
            indices.push_back(tr);

            indices.push_back(tr);
            indices.push_back(bl);
            indices.push_back(br);
        }
    }
}

void WaterMesh::updateHeights(const std::vector<float>& heights) {
    int vertCount = gridW * gridH;
    if (static_cast<int>(heights.size()) != vertCount) return;

    for (int i = 0; i < vertCount; ++i) {
        vertices[i * 6 + 1] = heights[i];
    }

    computeNormals();
    uploadToGPU();
}

void WaterMesh::computeNormals() {
    // Finite-difference normal computation
    for (int z = 0; z < gridH; ++z) {
        for (int x = 0; x < gridW; ++x) {
            int idx = z * gridW + x;

            float hL = (x > 0)          ? vertices[(idx - 1) * 6 + 1]     : vertices[idx * 6 + 1];
            float hR = (x < gridW - 1)   ? vertices[(idx + 1) * 6 + 1]     : vertices[idx * 6 + 1];
            float hD = (z > 0)          ? vertices[(idx - gridW) * 6 + 1]  : vertices[idx * 6 + 1];
            float hU = (z < gridH - 1)   ? vertices[(idx + gridW) * 6 + 1]  : vertices[idx * 6 + 1];

            float nx = (hL - hR) / (2.0f * spacing);
            float nz = (hD - hU) / (2.0f * spacing);
            float ny = 1.0f;

            float len = std::sqrt(nx * nx + ny * ny + nz * nz);
            vertices[idx * 6 + 3] = nx / len;
            vertices[idx * 6 + 4] = ny / len;
            vertices[idx * 6 + 5] = nz / len;
        }
    }
}

void WaterMesh::uploadToGPU() {
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
                    vertices.data());
}

void WaterMesh::draw() const {
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void WaterMesh::destroy() {
    if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
    if (vbo) { glDeleteBuffers(1, &vbo); vbo = 0; }
    if (ebo) { glDeleteBuffers(1, &ebo); ebo = 0; }
}
