#pragma once
#include <glad/gl.h>

/// Concentric multi-ring quad-patch mesh centered at (0, 0) in local XZ space.
/// Each ring doubles the patch size of the previous ring while leaving a hollow
/// interior occupied by the finer inner ring, guaranteeing exact 2:1 edge
/// transitions and massive horizon coverage with very few base patches.
class OceanMesh {
public:
    void init(float basePatchSize = 8.0f, int numRings = 7);
    void draw() const;
    void destroy();

    int   getPatchCount() const { return patchCount; }
    int   getRingCount() const { return ringCount; }
    float getBasePatchSize() const { return basePatchSize; }
    float getCoverageRadius() const { return coverageRadius; }

private:
    GLuint vao = 0;
    GLuint vbo = 0;

    int   vertexCount    = 0;
    int   patchCount     = 0;
    int   ringCount      = 0;
    float basePatchSize  = 8.0f;
    float coverageRadius = 4096.0f;
};
