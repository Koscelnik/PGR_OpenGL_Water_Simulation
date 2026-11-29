#version 410 core

layout(location = 0) in vec2  aLocalPos;
layout(location = 1) in float aRingLevel;

out vec2  vLocalPos;
out float vRingLevel;

void main() {
    vLocalPos  = aLocalPos;
    vRingLevel = aRingLevel;
}
