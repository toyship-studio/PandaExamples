// The field: a sheet in front of the camera. Whatever the window is, the material says which grain
// is in the middle of it and how many of them there are up and down.
#include "panda/draw.hlsli"
#include "field.hlsli"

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
    float2 grain : TEXCOORD0; // the place in the field, in grains: x to the right, y down
};

VSOutput main(VSInput input) {
    const float4 worldPos = mul(modelMtx, float4(input.position, 1.0));
    VSOutput output;
    output.position = mul(projViewMtx, worldPos);
    output.grain = window.xy + worldPos.xy * float2(window.z, -window.z);
    return output;
}
