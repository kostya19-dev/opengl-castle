#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;
layout(location = 3) in float aMaterial;

uniform mat4 uViewProjection;
uniform mat4 uLightSpace;
uniform float uTime;

out vec3 vPosition;
out vec3 vNormal;
out vec3 vColor;
out vec4 vLightPosition;
flat out int vMaterial;

const int WATER = 6;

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

void main() {
    vMaterial = int(aMaterial + 0.5);
    vec3 position = aPosition;
    vec3 normal = aNormal;
    if (vMaterial == WATER) {
        position = waves(aPosition, normal);
    }
    vPosition = position;
    vNormal = normal;
    vColor = aColor;
    vLightPosition = uLightSpace * vec4(position, 1.0);
    gl_Position = uViewProjection * vec4(position, 1.0);
}
