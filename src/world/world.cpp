#include "world/world.hpp"

namespace castle {

World buildWorld(const WorldSettings &settings) {
    World world;
    world.solid = buildTerrain(settings.terrain, settings.terrainResolution);
    world.solid.append(buildFortress(settings.fortress));
    world.solid.append(buildScenery(settings.terrain, settings.scenery));
    bakeOcclusion(world.solid, settings.terrain, settings.occlusion);
    world.water = buildWater(settings.terrain, settings.waterCellSize);
    world.bounds = world.solid.bounds();
    world.waterLevel = settings.terrain.waterLevel;
    return world;
}

}
