#pragma once

#include "geometry/mesh_data.hpp"

namespace castle::palette {

inline constexpr Surface stone{Material::Stone, {0.62f, 0.60f, 0.56f}};
inline constexpr Surface darkStone{Material::Stone, {0.46f, 0.45f, 0.43f}};
inline constexpr Surface plaster{Material::Plaster, {0.86f, 0.80f, 0.68f}};
inline constexpr Surface redRoof{Material::Roof, {0.62f, 0.20f, 0.16f}};
inline constexpr Surface slateRoof{Material::Roof, {0.28f, 0.31f, 0.38f}};
inline constexpr Surface thatch{Material::Roof, {0.55f, 0.40f, 0.22f}};
inline constexpr Surface wood{Material::Wood, {0.42f, 0.28f, 0.16f}};
inline constexpr Surface darkWood{Material::Wood, {0.26f, 0.17f, 0.10f}};
inline constexpr Surface iron{Material::Metal, {0.22f, 0.22f, 0.24f}};
inline constexpr Surface gold{Material::Metal, {0.80f, 0.64f, 0.24f}};
inline constexpr Surface window{Material::Window, {0.08f, 0.07f, 0.06f}};
inline constexpr Surface crimson{Material::Banner, {0.70f, 0.08f, 0.10f}};
inline constexpr Surface royalBlue{Material::Banner, {0.12f, 0.22f, 0.62f}};
inline constexpr Surface water{Material::Water, {0.16f, 0.34f, 0.40f}};
inline constexpr Surface meadow{Material::Grass, {0.30f, 0.47f, 0.19f}};
inline constexpr Surface dryGrass{Material::Grass, {0.44f, 0.50f, 0.22f}};
inline constexpr Surface mud{Material::Dirt, {0.36f, 0.29f, 0.20f}};
inline constexpr Surface gravel{Material::Dirt, {0.56f, 0.48f, 0.36f}};
inline constexpr Surface pine{Material::Foliage, {0.15f, 0.30f, 0.15f}};
inline constexpr Surface bark{Material::Wood, {0.30f, 0.21f, 0.13f}};
inline constexpr Surface rock{Material::Stone, {0.50f, 0.49f, 0.47f}};

}
