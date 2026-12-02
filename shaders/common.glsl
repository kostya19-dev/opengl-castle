float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec2 p) {
    vec2 cell = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float bottom = mix(hash(cell), hash(cell + vec2(1.0, 0.0)), u.x);
    float top = mix(hash(cell + vec2(0.0, 1.0)), hash(cell + vec2(1.0, 1.0)), u.x);
    return mix(bottom, top, u.y);
}

float fbm(vec2 p) {
    float sum = 0.0;
    float amplitude = 0.5;
    for (int octave = 0; octave < 5; ++octave) {
        sum += amplitude * noise(p);
        p = p * 2.03 + vec2(17.3, -9.1);
        amplitude *= 0.5;
    }
    return sum;
}

vec3 skyGradient(vec3 direction, vec3 horizon, vec3 zenith) {
    float height = clamp(direction.y, 0.0, 1.0);
    return mix(horizon, zenith, pow(height, 0.55));
}

vec4 present(vec3 color, float exposure, float alpha) {
    vec3 mapped = vec3(1.0) - exp(-color * exposure);
    return vec4(pow(mapped, vec3(1.0 / 2.2)), alpha);
}
