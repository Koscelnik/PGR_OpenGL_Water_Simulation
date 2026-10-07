#version 410 core

layout(location = 0) in vec3 aPos;

uniform mat4 uView;
uniform mat4 uProjection;
uniform vec3 uCenter;
uniform float uRadius;

out vec2 vLocalPos;

void main() {
    vLocalPos = aPos.xz;
    vec3 world = vec3(aPos.x * uRadius + uCenter.x, uCenter.y + 0.02, aPos.z * uRadius + uCenter.z);
    gl_Position = uProjection * uView * vec4(world, 1.0);
}
