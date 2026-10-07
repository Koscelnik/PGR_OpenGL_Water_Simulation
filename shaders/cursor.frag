#version 410 core

in vec2 vLocalPos;

uniform vec4 uColor;
uniform float uIsActive; // 1.0 when actively disturbing/clicking, 0.0 when hovering

out vec4 FragColor;

void main() {
    float dist = length(vLocalPos);
    if (dist > 1.0) {
        discard;
    }

    // Outer smooth ring: from 0.82 to 0.98
    float ring = smoothstep(0.82, 0.88, dist) * (1.0 - smoothstep(0.94, 0.99, dist));

    // Inner subtle semi-transparent disc fill
    float innerFill = (1.0 - smoothstep(0.0, 0.82, dist)) * 0.12;

    // Center precision dot
    float centerDot = 1.0 - smoothstep(0.0, 0.09, dist);

    // Active click/drag ripple boost
    float activeGlow = uIsActive * 0.35 * (1.0 - smoothstep(0.0, 0.85, dist));

    float alpha = clamp(ring * 0.95 + innerFill + centerDot * 0.85 + activeGlow, 0.0, 1.0) * uColor.a;

    vec3 col = uColor.rgb;
    if (uIsActive > 0.5) {
        col = mix(col, vec3(1.0), 0.35); // Brighten ring during active disturbance
    }

    FragColor = vec4(col, alpha);
}
