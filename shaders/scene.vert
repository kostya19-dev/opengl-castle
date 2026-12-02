#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;
layout(location = 3) in float aMaterial;
layout(location = 4) in float aSway;
layout(location = 5) in vec2 aUv;
layout(location = 6) in float aOcclusion;
layout(location = 7) in float aClearance;

uniform mat4 uViewProjection;
uniform mat4 uLightSpace;
uniform float uTime;

out vec3 vPosition;
out vec3 vNormal;
out vec3 vColor;
out vec2 vUv;
out float vOcclusion;
out float vClearance;
out vec4 vLightPosition;
flat out int vMaterial;

const int WATER = 6;
const int FOLIAGE = 7;
const int BANNER = 9;
const vec2 wind = vec2(0.96, 0.28);

vec3 waves(vec3 position, out vec3 normal) {
    float a = position.x * 0.55 + uTime * 1.3;
    float b = position.z * 0.48 + uTime * 1.05;
    float c = (position.x + position.z) * 0.9 + uTime * 1.9;
    float height = 0.07 * sin(a) + 0.05 * cos(b) + 0.025 * sin(c);
    float slopeX = 0.07 * 0.55 * cos(a) + 0.025 * 0.9 * cos(c);
    float slopeZ = -0.05 * 0.48 * sin(b) + 0.025 * 0.9 * cos(c);
    normal = normalize(vec3(-slopeX, 1.0, -slopeZ));
    return position + vec3(0.0, height, 0.0);
}

vec3 flutter(vec3 position) {
    float phase = uTime * 6.0 + position.x * 2.6 + position.y * 1.3;
    float ripple = sin(phase) * 0.2 + sin(phase * 1.7 + 1.3) * 0.08;
    return position + vec3(0.0, sin(phase * 0.5) * 0.04, ripple) * aSway;
}

vec3 bend(vec3 position) {
    float gust = 0.5 + 0.5 * sin(uTime * 0.7 + position.x * 0.05 + position.z * 0.04);
    float shiver = sin(uTime * 2.3 + position.x * 0.31 + position.z * 0.27);
    float push = (0.12 + 0.22 * gust) + 0.05 * shiver;
    return position + vec3(wind.x, 0.0, wind.y) * push * aSway;
}

void main() {
    vMaterial = int(aMaterial + 0.5);
    vec3 position = aPosition;
    vec3 normal = aNormal;
    if (vMaterial == WATER) {
        position = waves(aPosition, normal);
    } else if (vMaterial == BANNER) {
        position = flutter(aPosition);
    } else if (vMaterial == FOLIAGE) {
        position = bend(aPosition);
    }
    vPosition = position;
    vNormal = normal;
    vColor = aColor;
    vUv = aUv;
    vOcclusion = aOcclusion;
    vClearance = aClearance;
    vLightPosition = uLightSpace * vec4(position, 1.0);
    gl_Position = uViewProjection * vec4(position, 1.0);
}
