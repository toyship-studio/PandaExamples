// The sky of Flora: the light of its sun scattered by the air of the Earth (air.hlsli) — a noon, a
// sunset and a night come from one model with nothing to set between them, as the sun turns.
// The air is summed along a ray for every texel of the environment map, which is drawn again
// only when the sun moves or a field changes; a view shows the map and draws over it only what
// must be sharp — the disc of the sun. The sun lights the world through the same air: the
// script SunThroughAir gives the sun its color. The sky takes the strength of its sun from the
// intensity of the light (skySunLight.w), not from its color: the color is what the air has
// already made of it.
//
// Without the environment feature there is no map, and a view sums the air itself in fewer
// steps — the same sky, coarser, at the cost of every pixel of every frame.
#include "panda/sky.hlsli"
#include "air.hlsli"
#include "clouds.hlsli"
#if PANDA_FEATURE_ENVIRONMENT
#include "panda/environment.hlsli"
#endif

SkyOutput main(AirPixel input) {
    const float3 direction = skyDirection(input.ray);
    const float3 toSun = skySun.xyz;
    const float above = skySunLight.w * AIR_SUN_ABOVE; // the sun above the air
    [branch]
    if (skyDrawsMap()) {
        const float3 sky = airLight(input, direction, toSun, 32, 12);
        return skyOutput(cloudySky(input, sky, direction, toSun) * above, float3(0.0, 0.0, 0.0));
    }

    const float radiansPerPixel = max(length(ddx(direction)), length(ddy(direction)));
#if PANDA_FEATURE_ENVIRONMENT
    float2 mapSize;
    environmentMap.GetDimensions(mapSize.x, mapSize.y);
    const float lod = max(log2(max(radiansPerPixel * mapSize.x * 0.1591549, 1.0e-6)), 0.0);
    const float2 uv = environmentUv(direction);
    const float3 light =
        environmentMap.SampleLevel(environmentMapSampler, float2(uv.x, environmentPoleClamp(uv.y, mapSize.y, lod)), lod).rgb;
#else
    const float3 sky = airLight(input, direction, toSun, 12, 6);
    const float3 light = cloudySky(input, sky, direction, toSun) * above;
#endif

    // The disc of the sun: an edge of one pixel, a limb darker than the middle (the light of the
    // rim leaves the sun at a slant), the part under the horizon behind the land.
    float3 disc = float3(0.0, 0.0, 0.0);
    [branch]
    if (sunSize > 0.0 && skySun.w > 0.5) {
        const float radius = radians(min(sunSize, 90.0) * 0.5);
        const float angle = atan2(length(cross(direction, toSun)), dot(direction, toSun));
        const float edge = max(radiansPerPixel, 1.0e-5);
        const float inside = saturate((radius - angle) / edge + 0.5);
        [branch]
        if (inside > 0.0) {
            const float fromMiddle = saturate(angle / radius);
            const float limb = 1.0 - 0.6 * (1.0 - sqrt(1.0 - fromMiddle * fromMiddle));
            const float overLand = saturate(direction.y / edge + 0.5);
            disc = input.sunThrough * above * AIR_DISC_BRIGHTNESS * (inside * limb * overLand);
        }
    }
    return skyOutput(light, disc);
}
