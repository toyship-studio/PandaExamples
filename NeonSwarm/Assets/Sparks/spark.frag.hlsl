// A streak that is brightest along its middle, and glows: it is written to the light the bloom takes.
#include "spark.hlsli"

struct PSInput {
    float4 position : SV_POSITION;
    float4 color : TEXCOORD0;
    float2 across : TEXCOORD1;
    float reach : TEXCOORD2;
};

struct PSOutput {
    float4 color : SV_Target0;
    float4 emissive : SV_Target1;
};

PSOutput main(PSInput input) {
    // How far from the line in the middle of the streak: both of its ends are round.
    const float beyond = max(abs(input.across.y) - (input.reach - 1.0), 0.0);
    const float edge = saturate(1.0 - length(float2(input.across.x, beyond)));
    const float shape = edge * edge * (3.0 - 2.0 * edge);
    // Light adds to what is behind it. The blend mixes by alpha, so the light is put into a thin
    // alpha: it hides little of the background and comes through whole.
    const float cover = 0.12 * shape * input.color.a;
    const float3 light = input.color.rgb * (glow / 0.12);

    PSOutput output;
    output.color = float4(light, cover);
    output.emissive = float4(light, cover);
    return output;
}
