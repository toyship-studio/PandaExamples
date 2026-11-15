// The floor of the arena: a flat sheet, every vertex of it moved by the shocks and the dents.
#include "panda/draw.hlsli"
#include "floor.hlsli"

struct VSInput {
    float3 position : POSITION;
    float2 texCoord : TEXCOORD0;
    float3 normal : NORMAL;
    float4 color : COLOR0;
    float light : TEXCOORD1;
    uint id : TEXCOORD2;
};

struct VSOutput {
    float4 position : SV_POSITION;
    float3 worldPos : TEXCOORD0;
    float3 worldNormal : TEXCOORD1;
    float2 rest : TEXCOORD2;  // where the point lies when nothing moves it: the lines are drawn there
    float strain : TEXCOORD3; // how far it was moved
};

VSOutput main(VSInput input) {
    const float2 rest = input.texCoord;
    const float step = 0.25;
    const float3 here = floorBend(rest);
    const float3 right = floorBend(rest + float2(step, 0.0)) + float3(step, 0.0, 0.0);
    const float3 near = floorBend(rest + float2(0.0, step)) + float3(0.0, 0.0, step);

    VSOutput output;
    const float4 worldPos = mul(modelMtx, float4(input.position + here, 1.0));
    output.position = mul(projViewMtx, worldPos);
    output.worldPos = worldPos.xyz;
    output.worldNormal = normalize(cross(near - here, right - here));
    output.rest = rest;
    output.strain = length(here);
    return output;
}
