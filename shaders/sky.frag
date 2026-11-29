#version 410 core

in vec2 vNdc;

uniform mat4 uInvProjection;
uniform mat4 uInvView;
uniform vec3 uSunDir;
uniform vec3 uSkyZenithColor;
uniform vec3 uSkyHorizonColor;

out vec4 FragColor;

vec3 computeSkyColor(vec3 dir, vec3 sunDir) {
    float up = clamp(dir.y, 0.0, 1.0);
    float zenithFactor = pow(up, 0.55);
    vec3 sky = mix(uSkyHorizonColor, uSkyZenithColor, zenithFactor);

    // Warm atmospheric scattering glow near the sun & horizon
    float sunDot = max(dot(dir, sunDir), 0.0);
    float horizonGlow = pow(1.0 - up, 4.0) * pow(sunDot, 2.5);
    sky += vec3(0.45, 0.30, 0.16) * horizonGlow;

    // Mie forward scattering halo + crisp solar disc
    sky += vec3(1.0, 0.85, 0.62) * pow(sunDot, 12.0) * 0.35;
    sky += vec3(1.0, 0.96, 0.88) * pow(sunDot, 256.0) * 1.4;
    sky += vec3(2.2, 2.05, 1.75) * smoothstep(0.9993, 0.99985, sunDot);

    // Smooth ground/below-horizon fallback
    if (dir.y < 0.0) {
        sky = mix(uSkyHorizonColor, uSkyHorizonColor * 0.55, clamp(-dir.y * 4.0, 0.0, 1.0));
    }

    return sky;
}

void main() {
    vec4 viewPos = uInvProjection * vec4(vNdc, 1.0, 1.0);
    vec3 viewDir = normalize(viewPos.xyz / viewPos.w);
    vec3 rayDir  = normalize(mat3(uInvView) * viewDir);

    vec3 color = computeSkyColor(rayDir, normalize(uSunDir));
    FragColor = vec4(color, 1.0);
}
