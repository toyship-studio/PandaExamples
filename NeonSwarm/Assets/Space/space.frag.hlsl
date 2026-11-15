// What is around the arena: a dark nebula with stars in it.
#include "panda/sky.hlsli"
#include "panda/frame.hlsli"

cbuffer MATERIAL_FIELDS {
    float4 deep;   // @color
    float4 nebula; // @color
    float starGlow;
};

float hash(float3 cell) {
    return frac(sin(dot(cell, float3(127.1, 311.7, 74.7))) * 43758.5453);
}

float noise(float3 at) {
    const float3 cell = floor(at);
    const float3 inside = frac(at);
    const float3 share = inside * inside * (3.0 - 2.0 * inside);
    const float4 low = float4(hash(cell), hash(cell + float3(1, 0, 0)), hash(cell + float3(0, 1, 0)), hash(cell + float3(1, 1, 0)));
    const float4 high = float4(hash(cell + float3(0, 0, 1)), hash(cell + float3(1, 0, 1)), hash(cell + float3(0, 1, 1)), hash(cell + float3(1, 1, 1)));
    const float4 between = lerp(low, high, share.z);
    return lerp(lerp(between.x, between.y, share.x), lerp(between.z, between.w, share.x), share.y);
}

float stars(float3 direction, float density) {
    const float3 at = direction * density;
    const float3 cell = floor(at);
    const float chance = hash(cell);
    const float3 middle = cell + 0.5 + 0.3 * float3(hash(cell + 7.0), hash(cell + 13.0), hash(cell + 29.0)) - 0.15;
    const float twinkle = 0.75 + 0.25 * sin(frameTime.x * (1.0 + 3.0 * hash(cell + 3.0)) + 40.0 * chance);
    return step(0.97, chance) * smoothstep(0.17, 0.0, length(at - middle)) * twinkle;
}

SkyOutput main(SkyPixel input) {
    const float3 direction = skyDirection(input.ray);
    const float cloud = 0.6 * noise(direction * 4.0 + 3.0) + 0.3 * noise(direction * 9.0) + 0.1 * noise(direction * 21.0);
    const float3 light = lerp(deep.rgb, nebula.rgb, smoothstep(0.42, 0.85, cloud));
    const float3 sparkle = starGlow * (stars(direction, 43.0) + 0.6 * stars(direction, 87.0)) * float3(0.8, 0.9, 1.0);
    return skyOutput(light + sparkle, float3(0.0, 0.0, 0.0));
}
