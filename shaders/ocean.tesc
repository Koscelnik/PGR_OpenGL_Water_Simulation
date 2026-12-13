#version 410 core

layout(vertices = 4) out;

in vec2  vLocalPos[];
in float vRingLevel[];

out vec2  tcsLocalPos[];
out float tcsRingLevel[];
patch out float tcsAvgTess;

uniform mat4  uViewProj;
uniform vec3  uCameraPos;
uniform vec2  uGridOrigin;
uniform float uBasePatchSize;
uniform int   uMaxRing;
uniform float uLodScale;
uniform float uMaxTess;
uniform float uFixedTess;
uniform float uLodDistExp;
uniform int   uEnableLOD;
uniform int   uEnableFrustumCull;
uniform float uMaxWaveHeight;
uniform float uMaxHorizDisp;
uniform int   uBlendLocalWater;
uniform vec2  uLocalCenter;
uniform vec2  uLocalHalfSize;

float computeBaseTess(vec2 worldMid, float edgeLen, float maxT) {
    if (uEnableLOD == 0) {
        return clamp(floor(uFixedTess + 0.5), 1.0, maxT);
    }
    float dist = length(vec3(worldMid.x, 0.0, worldMid.y) - uCameraPos);
    float distFactor = max(dist, 4.0) * pow(max(dist / 60.0, 1.0), uLodDistExp);
    float raw = (uLodScale * edgeLen) / distFactor;
    float baseTess = clamp(floor(raw + 0.5), 1.0, maxT);

    // Boost tessellation inside the close local distortion zone so wave-equation ripples are crisp
    if (uBlendLocalWater != 0 && uLocalHalfSize.x > 0.0 && uLocalHalfSize.y > 0.0) {
        if (abs(worldMid.x - uLocalCenter.x) <= uLocalHalfSize.x + edgeLen + uMaxHorizDisp &&
            abs(worldMid.y - uLocalCenter.y) <= uLocalHalfSize.y + edgeLen + uMaxHorizDisp) {
            float targetLocalTess = clamp(floor(edgeLen / 0.5 + 0.5), 1.0, maxT);
            baseTess = max(baseTess, targetLocalTess);
        }
    }
    return baseTess;
}

float computeSeamSafeEdgeTess(vec2 pA, vec2 pB, int ring, float S) {
    vec2 mid = 0.5 * (pA + pB);
    float halfOuter = 8.0 * S;
    float halfInner = 4.0 * S;
    float eps = 0.01 * S;
    float clampedMax = clamp(uMaxTess, 2.0, 64.0);
    float halfMax = max(1.0, floor(clampedMax * 0.5));

    // Outer boundary of this ring (shared with ring + 1)
    if (ring < uMaxRing) {
        bool onOuterX = abs(abs(mid.x) - halfOuter) < eps;
        bool onOuterZ = abs(abs(mid.y) - halfOuter) < eps;
        if (onOuterX || onOuterZ) {
            float parentS = 2.0 * S;
            vec2 parentMid = mid;
            if (onOuterX) {
                parentMid.y = (floor(mid.y / parentS) + 0.5) * parentS;
            } else {
                parentMid.x = (floor(mid.x / parentS) + 0.5) * parentS;
            }
            return computeBaseTess(uGridOrigin + parentMid, S, halfMax);
        }
    }

    // Inner boundary of this ring (shared with ring - 1)
    if (ring > 0) {
        bool onInnerX = abs(abs(mid.x) - halfInner) < eps && abs(mid.y) < halfInner;
        bool onInnerZ = abs(abs(mid.y) - halfInner) < eps && abs(mid.x) < halfInner;
        if (onInnerX || onInnerZ) {
            return 2.0 * computeBaseTess(uGridOrigin + mid, 0.5 * S, halfMax);
        }
    }

    return computeBaseTess(uGridOrigin + mid, S, clampedMax);
}

bool isPatchFrustumCulled() {
    vec2 minXZ = min(min(vLocalPos[0], vLocalPos[1]), min(vLocalPos[2], vLocalPos[3])) + uGridOrigin;
    vec2 maxXZ = max(max(vLocalPos[0], vLocalPos[1]), max(vLocalPos[2], vLocalPos[3])) + uGridOrigin;

    minXZ -= vec2(uMaxHorizDisp);
    maxXZ += vec2(uMaxHorizDisp);

    float minY = -uMaxWaveHeight;
    float maxY =  uMaxWaveHeight;

    vec4 corners[8];
    corners[0] = uViewProj * vec4(minXZ.x, minY, minXZ.y, 1.0);
    corners[1] = uViewProj * vec4(maxXZ.x, minY, minXZ.y, 1.0);
    corners[2] = uViewProj * vec4(maxXZ.x, minY, maxXZ.y, 1.0);
    corners[3] = uViewProj * vec4(minXZ.x, minY, maxXZ.y, 1.0);
    corners[4] = uViewProj * vec4(minXZ.x, maxY, minXZ.y, 1.0);
    corners[5] = uViewProj * vec4(maxXZ.x, maxY, minXZ.y, 1.0);
    corners[6] = uViewProj * vec4(maxXZ.x, maxY, maxXZ.y, 1.0);
    corners[7] = uViewProj * vec4(minXZ.x, maxY, maxXZ.y, 1.0);

    int outLeft = 0, outRight = 0, outBottom = 0, outTop = 0, outNear = 0, outFar = 0;
    for (int i = 0; i < 8; ++i) {
        vec4 c = corners[i];
        if (c.x < -c.w) outLeft++;
        if (c.x >  c.w) outRight++;
        if (c.y < -c.w) outBottom++;
        if (c.y >  c.w) outTop++;
        if (c.z < -c.w) outNear++;
        if (c.z >  c.w) outFar++;
    }

    return (outLeft == 8 || outRight == 8 ||
            outBottom == 8 || outTop == 8 ||
            outNear == 8 || outFar == 8);
}

void main() {
    tcsLocalPos[gl_InvocationID]  = vLocalPos[gl_InvocationID];
    tcsRingLevel[gl_InvocationID] = vRingLevel[gl_InvocationID];

    if (gl_InvocationID == 0) {
        if (uEnableFrustumCull != 0 && isPatchFrustumCulled()) {
            gl_TessLevelOuter[0] = 0.0;
            gl_TessLevelOuter[1] = 0.0;
            gl_TessLevelOuter[2] = 0.0;
            gl_TessLevelOuter[3] = 0.0;
            gl_TessLevelInner[0] = 0.0;
            gl_TessLevelInner[1] = 0.0;
            tcsAvgTess = 0.0;
            return;
        }

        int ring = int(round(vRingLevel[0]));
        float S = uBasePatchSize * exp2(float(ring));

        // Quad vertices: p0=(0,0), p1=(1,0), p2=(1,1), p3=(0,1)
        float outer0 = computeSeamSafeEdgeTess(vLocalPos[0], vLocalPos[3], ring, S); // u = 0
        float outer1 = computeSeamSafeEdgeTess(vLocalPos[0], vLocalPos[1], ring, S); // v = 0
        float outer2 = computeSeamSafeEdgeTess(vLocalPos[1], vLocalPos[2], ring, S); // u = 1
        float outer3 = computeSeamSafeEdgeTess(vLocalPos[3], vLocalPos[2], ring, S); // v = 1

        gl_TessLevelOuter[0] = outer0;
        gl_TessLevelOuter[1] = outer1;
        gl_TessLevelOuter[2] = outer2;
        gl_TessLevelOuter[3] = outer3;

        gl_TessLevelInner[0] = max(1.0, floor(0.5 * (outer1 + outer3) + 0.5));
        gl_TessLevelInner[1] = max(1.0, floor(0.5 * (outer0 + outer2) + 0.5));

        tcsAvgTess = 0.25 * (outer0 + outer1 + outer2 + outer3);
    }
}
