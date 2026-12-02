#version 330 core

#include "common.glsl"

in vec2 vScreen;

uniform mat4 uInverseViewProjection;
uniform vec3 uCameraPosition;
uniform vec3 uSunDirection;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uHorizonColor;
uniform float uExposure;
uniform float uTime;

out vec4 fragColor;

vec3 clouds(vec3 color, vec3 direction) {
    if (direction.y <= 0.0) {
        return color;
    }
    vec2 plane = direction.xz / (direction.y + 0.08) * 1.1 + vec2(uTime * 0.012, uTime * 0.004);
    float density = smoothstep(0.42, 0.72, fbm(plane));
    float toSun = max(dot(direction, uSunDirection), 0.0);
    vec3 lit = mix(uHorizonColor * 1.1, vec3(1.0), 0.6) + uSunColor * 0.25 * pow(toSun, 6.0);
    float fade = smoothstep(0.0, 0.07, direction.y);
    return mix(color, lit, density * fade * 0.9);
}

void main() {
    vec4 far = uInverseViewProjection * vec4(vScreen, 1.0, 1.0);
    vec3 direction = normalize(far.xyz / far.w - uCameraPosition);
    vec3 color = skyGradient(direction, uHorizonColor, uSkyColor);
    float toSun = max(dot(direction, uSunDirection), 0.0);
    color += uSunColor * (pow(toSun, 900.0) * 6.0 + pow(toSun, 12.0) * 0.12);
    color = clouds(color, direction);
    fragColor = present(color, uExposure, 1.0);
}
