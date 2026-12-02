#version 330 core

in vec2 vScreen;

uniform mat4 uInverseViewProjection;
uniform vec3 uCameraPosition;
uniform vec3 uSunDirection;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uHorizonColor;
uniform float uExposure;

out vec4 fragColor;

void main() {
    vec4 far = uInverseViewProjection * vec4(vScreen, 1.0, 1.0);
    vec3 direction = normalize(far.xyz / far.w - uCameraPosition);
    float height = clamp(direction.y, 0.0, 1.0);
    vec3 color = mix(uHorizonColor, uSkyColor, pow(height, 0.6));
    float toSun = max(dot(direction, uSunDirection), 0.0);
    color += uSunColor * (pow(toSun, 900.0) * 6.0 + pow(toSun, 12.0) * 0.12);
    color = vec3(1.0) - exp(-color * uExposure);
    fragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
