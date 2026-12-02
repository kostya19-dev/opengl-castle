#version 330 core

in vec3 vPosition;
in vec3 vNormal;
in vec3 vColor;
in vec4 vLightPosition;
flat in int vMaterial;

uniform vec3 uCameraPosition;
uniform vec3 uSunDirection;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uHorizonColor;
uniform vec3 uGroundColor;
uniform float uFogDensity;
uniform float uExposure;
uniform float uTime;
uniform sampler2D uShadowMap;

out vec4 fragColor;

const int STONE = 0;
const int PLASTER = 1;
const int ROOF = 2;
const int WOOD = 3;
const int GRASS = 4;
const int DIRT = 5;
const int WATER = 6;
const int FOLIAGE = 7;
const int METAL = 8;
const int WINDOW = 10;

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

vec2 surfaceCoordinates(vec3 position, vec3 normal) {
    vec3 axis = abs(normal);
    if (axis.y > 0.8) {
        return position.xz;
    }
    return axis.x > axis.z ? vec2(position.z, position.y) : vec2(position.x, position.y);
}

float grid(vec2 f, vec2 edge) {
    vec2 inside = smoothstep(vec2(0.0), edge, f) * smoothstep(vec2(0.0), edge, 1.0 - f);
    return inside.x * inside.y;
}

vec3 masonry(vec3 albedo, vec3 position, vec3 normal) {
    vec2 uv = surfaceCoordinates(position, normal) * vec2(1.5, 3.0);
    uv.x += mod(floor(uv.y), 2.0) * 0.5;
    vec2 cell = floor(uv);
    float block = grid(fract(uv), vec2(0.05, 0.09));
    float tint = 0.82 + 0.3 * hash(cell);
    float weathering = 0.85 + 0.15 * noise(position.xz * 0.7 + position.y * 0.9);
    return mix(albedo * 0.5, albedo * tint, block) * weathering;
}

vec3 tiles(vec3 albedo, vec3 position, vec3 normal) {
    vec2 uv = surfaceCoordinates(position, normal) * vec2(2.6, 4.2);
    uv.x += mod(floor(uv.y), 2.0) * 0.5;
    float lap = 0.7 + 0.3 * smoothstep(0.0, 0.35, fract(uv.y));
    return albedo * lap * (0.85 + 0.25 * hash(floor(uv)));
}

vec3 planks(vec3 albedo, vec3 position, vec3 normal) {
    vec2 uv = surfaceCoordinates(position, normal);
    float grain = 0.85 + 0.15 * sin(uv.y * 38.0 + noise(uv * vec2(2.0, 12.0)) * 6.0);
    float across = fract(uv.x * 3.0);
    float seam = smoothstep(0.0, 0.06, min(across, 1.0 - across));
    return albedo * grain * mix(0.6, 1.0, seam);
}

vec3 meadow(vec3 albedo, vec3 position) {
    float patches = 0.78 + 0.42 * noise(position.xz * 0.3);
    float blades = 0.9 + 0.15 * noise(position.xz * 5.0);
    return albedo * patches * blades;
}

vec3 albedoOf(int material, vec3 position, vec3 normal) {
    vec3 albedo = pow(vColor, vec3(2.2));
    if (material == STONE) {
        return masonry(albedo, position, normal);
    }
    if (material == ROOF) {
        return tiles(albedo, position, normal);
    }
    if (material == WOOD) {
        return planks(albedo, position, normal);
    }
    if (material == GRASS || material == FOLIAGE) {
        return meadow(albedo, position);
    }
    if (material == DIRT || material == PLASTER) {
        return albedo * (0.85 + 0.25 * noise(position.xz * 1.7 + position.y));
    }
    return albedo;
}

float shadowFactor(vec3 normal) {
    vec3 projected = vLightPosition.xyz / vLightPosition.w * 0.5 + 0.5;
    if (projected.z > 1.0) {
        return 1.0;
    }
    float bias = max(0.0012 * (1.0 - dot(normal, uSunDirection)), 0.0003);
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    float lit = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float depth = texture(uShadowMap, projected.xy + vec2(x, y) * texel).r;
            lit += projected.z - bias <= depth ? 1.0 : 0.0;
        }
    }
    return lit / 9.0;
}

vec3 rippleNormal(vec3 normal) {
    vec2 p = vPosition.xz * 1.7;
    float dx = noise(p + vec2(uTime * 0.6, 0.0)) - noise(p + vec2(0.4 + uTime * 0.6, 0.0));
    float dz = noise(p + vec2(0.0, uTime * 0.5)) - noise(p + vec2(0.0, 0.4 + uTime * 0.5));
    return normalize(normal + vec3(dx, 0.0, dz) * 0.35);
}

vec3 skyAlong(vec3 direction) {
    float height = clamp(direction.y, 0.0, 1.0);
    return mix(uHorizonColor, uSkyColor, pow(height, 0.6));
}

void main() {
    vec3 normal = normalize(vNormal);
    if (!gl_FrontFacing) {
        normal = -normal;
    }
    vec3 toCamera = uCameraPosition - vPosition;
    float distance = length(toCamera);
    vec3 view = toCamera / distance;
    if (vMaterial == WATER) {
        normal = rippleNormal(normal);
    }
    vec3 albedo = albedoOf(vMaterial, vPosition, normal);
    float shadow = shadowFactor(normal);
    float diffuse = max(dot(normal, uSunDirection), 0.0);
    vec3 ambient = mix(uGroundColor, uSkyColor, normal.y * 0.5 + 0.5) * 0.45;
    vec3 color = albedo * (ambient + uSunColor * diffuse * shadow);
    vec3 halfway = normalize(uSunDirection + view);
    float alpha = 1.0;
    if (vMaterial == METAL || vMaterial == WINDOW) {
        color += uSunColor * pow(max(dot(normal, halfway), 0.0), 60.0) * 0.4 * shadow;
    }
    if (vMaterial == WATER) {
        float fresnel = pow(1.0 - max(dot(normal, view), 0.0), 4.0);
        vec3 reflection = skyAlong(reflect(-view, normal));
        color = mix(color, reflection, 0.25 + 0.6 * fresnel);
        color += uSunColor * pow(max(dot(normal, halfway), 0.0), 180.0) * 1.4 * shadow;
        alpha = mix(0.72, 0.96, fresnel);
    }
    float fog = 1.0 - exp(-pow(distance * uFogDensity, 2.0));
    vec3 haze = skyAlong(normalize(vec3(-view.x, 0.05, -view.z)));
    color = mix(color, haze, fog);
    color = vec3(1.0) - exp(-color * uExposure);
    fragColor = vec4(pow(color, vec3(1.0 / 2.2)), alpha);
}
