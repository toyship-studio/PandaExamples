// The sky of Flora: the air of the Earth (air.hlsli). The vertex computes what is the same for
// every direction of a draw — the sun at the eye, and, where the air is summed (the map), the
// light scattered more than once at the heights of AIR_LEVELS — so a pixel does not compute it
// again.
#include "panda/sky.hlsli"
#include "air.hlsli"

AirPixel main(SkyVertex input) {
    const SkyPixel sky = skyVertex(input);
    AirPixel output;
    output.position = sky.position;
    output.ray = sky.ray;
    const float3 toSun = skySun.xyz;
    airAtEye(toSun, ground.rgb, output.sunThrough, output.groundLight);
    output.cloudSun = float3(0.0, 0.0, 0.0);
    output.again0 = float3(0.0, 0.0, 0.0);
    output.again1 = float3(0.0, 0.0, 0.0);
    output.again2 = float3(0.0, 0.0, 0.0);
    output.again3 = float3(0.0, 0.0, 0.0);
#if PANDA_FEATURE_ENVIRONMENT
    // A view shows the map: the air is summed only where the map is drawn.
    const bool sums = skyDrawsMap();
#else
    const bool sums = true;
#endif
    [branch]
    if (sums) {
        if (cloudCover > 0.0) { output.cloudSun = airSunlight(AIR_GROUND + 2.0, toSun.y, 12); }
        output.again0 = airMultiple(AIR_LEVELS.x, toSun.y, ground.rgb);
        output.again1 = airMultiple(AIR_LEVELS.y, toSun.y, ground.rgb);
        output.again2 = airMultiple(AIR_LEVELS.z, toSun.y, ground.rgb);
        output.again3 = airMultiple(AIR_LEVELS.w, toSun.y, ground.rgb);
    }
    return output;
}
