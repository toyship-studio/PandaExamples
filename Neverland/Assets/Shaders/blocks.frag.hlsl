// The blocks of Neverland: a matte surface in the light of a voxel world.
//
// The sun and its shadows are the engine's. Everything else is in the vertices, put there by the
// mesher of the game (Scripts/Neverland/src/World/Mesher.cpp) from the light of the cells:
//
//   color.rgb   the paint of the cell times the shade of the corner — the joints of the blocks
//               are darker (ambient occlusion), in sunlight too
//   color.a     how much of the lamps reaches the vertex, 0..1: the lamps of the world light the
//               cells around them, around the corners and not through the walls, and a frame
//               pays nothing for their number — the shader has no loop over lamps
//   light       how much of the sky the vertex sees, 0..1: it dims the light of the sky (the
//               ambient and the environment), so a room under a roof is in the half light
//
// A lamp is brighter at night: the game sets lampIntensity with the time of day. What glows
// (emissiveTexture) glows in the color of its vertex: a flame is orange, a painted lampshade
// shines in its paint.
cbuffer MATERIAL_FIELDS {
    float4 baseColorFactor; // @color
    float4 lampColor;       // @color
    float4 emissiveFactor;  // @color
    uint alphaMode;         // 0 — opaque, 1 — cut out below alphaCutoff (leaves, flowers)
    float alphaCutoff;
    uint doubleSided;
    float emissiveIntensity;
    float lampIntensity;
};

#include "panda/lighting.hlsli"

Texture2D baseColorTexture;
SamplerState baseColorTextureSampler;
Texture2D emissiveTexture;
SamplerState emissiveTextureSampler;

// The PS input mirrors the VS output including SV_POSITION: DXBC links the stages by registers.
struct PSInput {
    float4 position : SV_POSITION;
    float3 worldPos : TEXCOORD0;
    float3 worldNormal : TEXCOORD1;
    float2 fragTexCoord : TEXCOORD2;
    float4 fragColor : TEXCOORD3;
    float fragLight : TEXCOORD4;
    nointerpolation uint fragId : TEXCOORD5;
    bool isFrontFace : SV_IsFrontFace;
};

// Scene MRT: the second output is the emissive buffer (what glows; the bloom reads it).
struct PSOutput {
    float4 color : SV_Target0;
    float4 emissive : SV_Target1;
};

PSOutput main(PSInput input) {
    const float4 texel = baseColorTexture.Sample(baseColorTextureSampler, input.fragTexCoord);
    if (alphaMode == 1u && texel.a * baseColorFactor.a < alphaCutoff) {
        discard;
    }
    float3 normal = normalize(input.worldNormal);
    if (doubleSided != 0u && !input.isFrontFace) {
        normal = -normal;
    }
    const float3 albedo = texel.rgb * baseColorFactor.rgb * input.fragColor.rgb;

    // The sky, as much of it as the vertex sees.
    float3 light = ambientLight(normal) * input.fragLight;
    // The sun, where nothing stands before it. A side turned away from the sun does not ask for
    // the shadow: the lookup is what the shadows cost.
    if (sunDirectionIntensity.w > 0.0) {
        const float facing = saturate(dot(normal, normalize(sunDirectionIntensity.xyz)));
        [branch]
        if (facing > 0.0) {
            light += sunColor.rgb * (sunDirectionIntensity.w * facing * sunVisibility(input.worldPos, input.worldNormal, 1.0));
        }
    }
    // The lamps of the world around.
    light += lampColor.rgb * (lampIntensity * input.fragColor.a);

    const float3 glow = emissiveTexture.Sample(emissiveTextureSampler, input.fragTexCoord).rgb * emissiveFactor.rgb *
                        input.fragColor.rgb * emissiveIntensity;
    PSOutput output;
    output.color = float4(albedo * light + glow, 1.0);
    output.emissive = float4(glow, 1.0);
    return output;
}
