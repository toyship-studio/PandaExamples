// The floor of the arena: a dark gloss with a grid of light on it. The lamps of the ship, the shots
// and the blasts shine on both; the lines glow brighter where the sheet is strained.
#include "panda/lighting.hlsli"
#include "panda/brdf.hlsli"
#include "floor.hlsli"

struct PSInput {
    float4 position : SV_POSITION;
    float3 worldPos : TEXCOORD0;
    float3 worldNormal : TEXCOORD1;
    float2 rest : TEXCOORD2;
    float strain : TEXCOORD3;
};

struct PSOutput {
    float4 color : SV_Target0;
    float4 emissive : SV_Target1;
};

// The share of a pixel the lines of a grid cover. A line that is thinner than a pixel is drawn a
// pixel wide and as much dimmer: far lines fade instead of flickering.
float gridLines(float2 place, float cell, float width) {
    const float2 at = place / cell;
    const float2 pixel = max(fwidth(at), 1.0e-5);
    const float2 drawn = max(width / cell, pixel);
    const float2 distance = abs(frac(at + 0.5) - 0.5);
    float2 cover = 1.0 - smoothstep(0.5 * drawn - 0.5 * pixel, 0.5 * drawn + pixel, distance);
    cover *= saturate((width / cell) / drawn);
    return max(cover.x, cover.y);
}

PSOutput main(PSInput input) {
    const float3 normal = normalize(input.worldNormal);
    const float3 view = normalize(cameraPosition.xyz - input.worldPos);
    const float3 polish = float3(0.05, 0.05, 0.05);

    // What the lamps give: to the gloss of the ground, and to the lines whatever way they look.
    float3 onGround = ambientLight(normal) * groundColor.rgb;
    float3 onLines = float3(0.0, 0.0, 0.0);
    for (int i = 0; i < localLightCount(); ++i) {
        float3 toLamp;
        const float3 light = localLight(i, input.worldPos, toLamp);
        onGround += shadeLight(normal, view, toLamp, light * PI, groundColor.rgb / PI, 0.0, 0.42, polish);
        onLines += light;
    }

    const float strain = smoothstep(0.0, 1.0, input.strain);
    const float thin = gridLines(input.rest, 1.0, 0.045);
    const float bold = gridLines(input.rest, 4.0, 0.09);
    const float lines = max(0.45 * thin, bold);
    const float3 own = lerp(lineColor.rgb, crestColor.rgb, strain) * (lineGlow * (1.0 + 4.0 * strain));
    const float3 light = lines * (own + 0.6 * onLines);

    PSOutput output;
    output.color = float4(onGround + light, 1.0);
    output.emissive = float4(0.7 * light, 1.0);
    return output;
}
