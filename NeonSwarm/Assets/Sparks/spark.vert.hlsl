// A spark: a streak of light along its way. The emitter says how many, how fast, for how long and
// of what color; the way is this shader's own — out over the floor, braked by the air.
#include "panda/draw.hlsli"
#include "panda/particles.hlsli"
#include "spark.hlsli"

struct VSInput {
    float3 position : POSITION;
    float2 texCoord : TEXCOORD0;
    float3 normal : NORMAL;
    float4 color : COLOR0;
    float light : TEXCOORD1;
    uint id : TEXCOORD2;
    uint instanceId : PANDA_PARTICLE_ID;
};

struct VSOutput {
    float4 position : SV_POSITION;
    float4 color : TEXCOORD0;
    float2 across : TEXCOORD1; // over the streak from -1 to 1, along it in the same measure
    float reach : TEXCOORD2;    // half of its length in it: 1 is a round point
};

VSOutput main(VSInput input) {
    const Particle particle = particleOf(input.instanceId);
    float3 middle = particle.position;
    float3 way = particle.velocity;
    if (everyWay > 0.5) {
        // Out of the place of the blast: a turn, a speed and a rise of its own, and the air brakes it.
        const float3 blast = particleRecord(input.instanceId / max(particleMode.x, 1u)).from.xyz;
        const float turn = 6.2831853 * particleRandom(particle.key, 16u);
        const float speed = particleLife.z * (0.1 + 0.9 * particleRandom(particle.key, 17u));
        const float rise = lift * (particleRandom(particle.key, 18u) - 0.2);
        const float left = exp(-drag * particle.age); // of its speed
        way = normalize(float3(cos(turn), rise, sin(turn))) * (speed * left);
        middle = blast + way * ((1.0 - left) / (drag * max(left, 1.0e-4)));
    }

    // A slot without a living spark has no size: every vertex of it is at one point.
    const float width = particle.size;
    const float streak = particle.alive ? max(width, length(way) * trail) : 0.0;
    const float3 along = normalize(way + float3(0.0, 1.0e-5, 0.0));
    const float3 side = normalize(cross(along, cameraPosition.xyz - middle));
    const float3 worldPos = middle + side * (input.position.x * width) + along * (input.position.y * streak);

    VSOutput output;
    output.position = mul(projViewMtx, float4(worldPos, 1.0));
    output.color = particle.color;
    output.reach = streak / max(width, 1.0e-4);
    output.across = 2.0 * input.position.xy * float2(1.0, output.reach);
    return output;
}
