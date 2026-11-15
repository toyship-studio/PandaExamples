// The sky of a level: the color of the air from the horizon up, a haze below that the pillars of the
// track sink into, the light around the sun, thin clouds, stars. One shader and three skies: what a
// level looks like is the fields of its material (morning.mat, sunset.mat, night.mat).
#include "panda/sky.hlsli"

cbuffer MATERIAL_FIELDS {
    float4 zenith;    // @color the sky overhead
    float4 horizon;   // @color the sky at the horizon
    float4 haze;      // @color under the horizon
    float4 sunGlow;   // @color the air around the sun, or around the moon
    float brightness; // of all of it beside the sun: 1 — a bright day
    float sunSize;    // the disc across, degrees; 0 — none
    float clouds;     // thin clouds: 0 — none, 1 — many
    float stars;      // 0 — none, 1 — a clear night
};

// A number for a cell of a grid, the same every time.
float hash(float3 cell) {
    return frac(sin(dot(cell, float3(127.1, 311.7, 74.7))) * 43758.5453);
}

// A smooth noise from 0 to 1 over a plane.
float noise(float2 place) {
    const float2 cell = floor(place);
    const float2 share = frac(place);
    const float2 eased = share * share * (3.0 - 2.0 * share);
    const float a = hash(float3(cell, 0.0));
    const float b = hash(float3(cell + float2(1.0, 0.0), 0.0));
    const float c = hash(float3(cell + float2(0.0, 1.0), 0.0));
    const float d = hash(float3(cell + float2(1.0, 1.0), 0.0));
    return lerp(lerp(a, b, eased.x), lerp(c, d, eased.x), eased.y);
}

// How much of a thin cloud lies in a direction: a layer high above, drawn out by the wind.
float cirrus(float3 direction) {
    float2 place = direction.xz / (max(direction.y, 0.0) + 0.18) * float2(1.1, 2.6);
    float sum = 0.0;
    float share = 0.5;
    for (int octave = 0; octave < 4; octave++) {
        sum += share * noise(place);
        place = place * 2.1 + float2(3.7, 1.3);
        share *= 0.5;
    }
    return smoothstep(0.42, 0.85, sum) * smoothstep(0.02, 0.3, direction.y);
}

// A star in some cells of a grid over the sky, each of its own brightness.
float starlight(float3 direction) {
    const float3 place = direction * 90.0;
    const float3 cell = floor(place);
    const float chance = hash(cell);
    const float3 middle = cell + 0.3 + 0.4 * float3(hash(cell + 1.7), hash(cell + 3.1), hash(cell + 5.9));
    const float size = 0.05 + 0.10 * frac(chance * 571.0);
    return step(0.985, chance) * smoothstep(size, 0.0, distance(place, middle));
}

SkyOutput main(SkyPixel input) {
    const float3 direction = skyDirection(input.ray);
    const float up = saturate(direction.y);
    const float facing = saturate(dot(direction, skySun.xyz));

    float3 light = lerp(horizon.rgb, zenith.rgb, pow(up, 0.55));
    light = lerp(light, haze.rgb, smoothstep(0.05, -0.25, direction.y));
    light = lerp(light, lerp(float3(1.0, 1.0, 1.0), sunGlow.rgb, 0.4), clouds * 0.65 * cirrus(direction));
    light += sunGlow.rgb * (0.22 * pow(facing, 6.0) + 0.5 * pow(facing, 48.0));
    light *= brightness;

    // Only the eye sees the stars and the disc: the world is lit by its sun, not by a spot of its sky.
    float3 seen = float3(1.0, 0.95, 0.85) * stars * starlight(direction) * smoothstep(0.0, 0.25, direction.y);
    const float radius = radians(sunSize * 0.5);
    if (sunSize > 0.0 && skySun.w > 0.5) {
        const float angle = acos(clamp(dot(direction, skySun.xyz), -1.0, 1.0));
        seen += sunGlow.rgb * brightness * 6.0 * (1.0 - smoothstep(radius * 0.85, radius, angle));
    }
    return skyOutput(light, seen);
}
