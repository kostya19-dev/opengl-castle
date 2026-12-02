#version 330 core

#include "common.glsl"

in vec2 vScreen;

uniform mat4 uInverseViewProjection;
uniform vec3 uCameraPosition;
uniform vec3 uSunDirection;
uniform vec3 uSunColor;
uniform vec3 uMoonDirection;
uniform vec3 uSkyColor;
uniform vec3 uHorizonColor;
uniform float uNight;
uniform float uExposure;
uniform float uTime;

out vec4 fragColor;

vec3 stars(vec3 direction) {
    vec2 grid = direction.xz / (direction.y + 1.0) * 220.0;
    vec2 cell = floor(grid);
    float star = step(0.9965, hash(cell));
    float shape = smoothstep(0.35, 0.0, length(fract(grid) - 0.5));
    float twinkle = 0.6 + 0.4 * sin(uTime * 3.0 + hash(cell + 7.0) * 40.0);
    return vec3(0.9, 0.95, 1.0) * star * shape * twinkle * smoothstep(0.0, 0.15, direction.y) * uNight;
}

vec3 celestial(vec3 direction) {
    float toSun = max(dot(direction, uSunDirection), 0.0);
    float toMoon = max(dot(direction, uMoonDirection), 0.0);
    vec3 sun = uSunColor * (pow(toSun, 900.0) * 6.0 + pow(toSun, 12.0) * 0.12);
    vec3 moon = vec3(0.75, 0.82, 1.0) * (smoothstep(0.9993, 0.9996, toMoon) * 1.5 + pow(toMoon, 40.0) * 0.05);
    return sun + moon * uNight;
}

vec3 clouds(vec3 color, vec3 direction) {
    if (direction.y <= 0.0) {
        return color;
    }
    vec2 plane = direction.xz / (direction.y + 0.08) * 1.1 + vec2(uTime * 0.012, uTime * 0.004);
    float density = smoothstep(0.42, 0.72, fbm(plane));
    float brightness = max(uHorizonColor.r, max(uHorizonColor.g, uHorizonColor.b)) * 1.1;
    float toSun = max(dot(direction, uSunDirection), 0.0);
    vec3 glow = uSunColor * 0.25 * pow(toSun, 6.0) * (1.0 - uNight);
    vec3 lit = mix(uHorizonColor * 1.1, vec3(brightness), 0.6) + glow;
    float fade = smoothstep(0.0, 0.07, direction.y);
    return mix(color, lit, density * fade * 0.9);
}

void main() {
    vec4 far = uInverseViewProjection * vec4(vScreen, 1.0, 1.0);
    vec3 direction = normalize(far.xyz / far.w - uCameraPosition);
    vec3 color = skyGradient(direction, uHorizonColor, uSkyColor);
    color += stars(direction) + celestial(direction);
    color = clouds(color, direction);
    fragColor = present(color, uExposure, 1.0);
}
