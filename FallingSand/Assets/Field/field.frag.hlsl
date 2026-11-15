// The field: the backdrop of the level, the grains over it and the light on both.
#include "panda/frame.hlsli"
#include "field.hlsli"

Texture2D grains; // a pixel for a grain: the game makes it in every frame
SamplerState grainsSampler;
Texture2D daylight; // the light in the caves, a pixel for a square of 4 grains; a half is a clear day
SamplerState daylightSampler;
Texture2D backdrop; // what is behind: the sky where it is transparent, else the wall of the cave
SamplerState backdropSampler;

struct PSInput {
    float4 position : SV_POSITION;
    float2 grain : TEXCOORD0;
};

struct PSOutput {
    float4 color : SV_Target0;
    float4 emissive : SV_Target1;
};

// The field goes on past its sides as in a mirror: there is no end of the world to be seen.
float2 inField(float2 at) {
    at.x = GRAINS.x - abs(GRAINS.x - abs(at.x));
    return clamp(at, 0.5, GRAINS - 0.5);
}

// The place to read a picture at so that its pixels are squares with a soft edge a pixel of the
// screen wide, whatever the size of the window is.
float2 crisp(float2 at, float2 pixel) {
    const float2 seam = floor(at + 0.5);
    return (seam + clamp((at - seam) / pixel, -0.5, 0.5)) / GRAINS;
}

// What the fourth byte of a grain says (src/picture/colors.rs).
float hides(float a) {
    return saturate(a * 255.0 / 127.0);
}

float glows(float a) {
    return saturate((a * 255.0 - 128.0) / 127.0);
}

float hidesAt(float2 at) {
    return hides(grains.SampleLevel(grainsSampler, inField(at) / GRAINS, 0.0).a);
}

float3 fromPicture(float3 color) {
    return pow(max(color, 0.0), 2.2);
}

PSOutput main(PSInput input) {
    const float2 pixel = max(fwidth(input.grain), 1.0e-4);
    const float2 at = inField(input.grain);
    const float2 place = crisp(at, pixel);
    const float3 light = 2.0 * daylight.Sample(daylightSampler, at / GRAINS).rgb;

    // The wall of the cave, darker where the ground in front of it throws a shadow.
    const float4 behind = backdrop.Sample(backdropSampler, place);
    const float shade = hidesAt(input.grain + float2(-2.5, -3.5));
    const float3 wall = behind.rgb * (0.16 + 0.9 * light) * (1.0 - 0.45 * shade);
    float3 color = lerp(behind.rgb, wall, behind.a);

    // The grains. One that has air above it catches the light, one that has it below is in the dark.
    const float4 grain = grains.SampleLevel(grainsSampler, place, 0.0);
    const float cover = input.grain.y > 0.0 ? hides(grain.a) : 0.0;
    const float hot = glows(grain.a);
    const float edge = 0.45 * (cover - hidesAt(input.grain - float2(0.0, 1.0))) - 0.25 * (cover - hidesAt(input.grain + float2(0.0, 1.0)));
    const float3 own = fromPicture(grain.rgb / max(cover, 0.01));
    const float shimmer = 1.0 + 0.15 * sin(3.0 * frameTime.x + 0.21 * floor(at.x) + 0.33 * floor(at.y));
    const float3 lit = own * (0.2 + 0.9 * light) * (1.0 + edge);
    const float3 burning = own * 1.4 * shimmer;
    color = lerp(color, lerp(lit, burning, hot), cover);

    // Past the sides of the field the ground gets dark.
    const float2 outside = max(abs(input.grain - 0.5 * GRAINS) - 0.5 * GRAINS, 0.0);
    const float away = saturate(max(outside.x, input.grain.y - GRAINS.y) / 60.0) * max(behind.a, cover);
    color = lerp(color, deep.rgb, away);

    // The ring of the brush.
    const float distance = abs(length(input.grain - brush.xy) - brush.z);
    const float ring = brush.z > 0.0 ? 1.0 - smoothstep(0.5 * pixel.x, 1.5 * pixel.x, distance) : 0.0;
    color = lerp(color, ringColor.rgb, ring * ringColor.a);

    PSOutput output;
    output.color = float4(color, 1.0);
    output.emissive = float4(burning * hot * cover * glow * (1.0 - away), 1.0);
    return output;
}
