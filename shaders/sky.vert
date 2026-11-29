#version 410 core

out vec2 vNdc;

void main() {
    // Fullscreen triangle covering [-1, 1] NDC
    vec2 pos[3] = vec2[3](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );
    vNdc = pos[gl_VertexID];
    gl_Position = vec4(vNdc, 0.9999, 1.0);
}
