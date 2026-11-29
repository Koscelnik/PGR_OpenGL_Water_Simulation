#include "ocean/OceanMesh.h"
#include <cmath>
#include <vector>

namespace {
struct OceanPatchVertex {
    float x;
    float z;
    float ringLevel;
};
} // namespace

void OceanMesh::init(float baseSize, int numRings) {
    destroy();

    basePatchSize = baseSize;
    ringCount = numRings;
    coverageRadius = 8.0f * basePatchSize * std::pow(2.0f, static_cast<float>(ringCount - 1));

    std::vector<OceanPatchVertex> verts;
    const int expectedPatches = 256 + (ringCount > 1 ? (ringCount - 1) * 192 : 0);
    verts.reserve(static_cast<size_t>(expectedPatches) * 4);

    for (int r = 0; r < ringCount; ++r) {
        const float S = basePatchSize * std::pow(2.0f, static_cast<float>(r));
        const float rf = static_cast<float>(r);

        for (int iz = -8; iz <= 7; ++iz) {
            for (int ix = -8; ix <= 7; ++ix) {
                // Skip interior cells covered by ring (r - 1)
                if (r > 0 && ix >= -4 && ix <= 3 && iz >= -4 && iz <= 3) {
                    continue;
                }

                float x0 = static_cast<float>(ix) * S;
                float x1 = static_cast<float>(ix + 1) * S;
                float z0 = static_cast<float>(iz) * S;
                float z1 = static_cast<float>(iz + 1) * S;

                // Patch corners ordered: (0,0), (1,0), (1,1), (0,1)
                verts.push_back({x0, z0, rf}); // p0: u=0, v=0
                verts.push_back({x1, z0, rf}); // p1: u=1, v=0
                verts.push_back({x1, z1, rf}); // p2: u=1, v=1
                verts.push_back({x0, z1, rf}); // p3: u=0, v=1
            }
        }
    }

    vertexCount = static_cast<int>(verts.size());
    patchCount = vertexCount / 4;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(verts.size() * sizeof(OceanPatchVertex)),
                 verts.data(), GL_STATIC_DRAW);

    // aLocalPos (location = 0)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(OceanPatchVertex), (void*)0);
    glEnableVertexAttribArray(0);

    // aRingLevel (location = 1)
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(OceanPatchVertex),
                          (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void OceanMesh::draw() const {
    if (!vao || vertexCount == 0) return;

    glBindVertexArray(vao);
    glPatchParameteri(GL_PATCH_VERTICES, 4);
    glDrawArrays(GL_PATCHES, 0, vertexCount);
    glBindVertexArray(0);
}

void OceanMesh::destroy() {
    if (vao) {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
    if (vbo) {
        glDeleteBuffers(1, &vbo);
        vbo = 0;
    }
    vertexCount = 0;
    patchCount = 0;
}
