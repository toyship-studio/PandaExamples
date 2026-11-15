// The leaves a crown drops, on their way down: a particle shader of the project (README, "The fall
// of the leaves"). The emitter stands in the middle of the crown of a tree world, stretched along
// its Y to the shape of the crown, its `emitRadius` the horizontal radius: a particle is born
// within that ball. The emitter emits all year round; a particle carries a leaf as often as the
// crown sheds at the year of its tree (seasonShedding — the very lots the leaves of the crown leave
// it by), so the fall begins with the first leaf that leaves the crown, is thickest when it sheds
// fastest and ends with the last one. The year and the colors are those of the crown material, the
// parent of the material of the fall.
//
// Nothing of a leaf is kept: where it is, is a function of its age. It falls at the steady speed of
// a thing the air holds, rocking on two swings and rolling or spinning, carried downwind, and goes
// on under the ground, which hides it where the ground really is, until its life ends.

#include "panda/draw.hlsli"
#include "panda/particles.hlsli"
#include "leaf_fall_fields.hlsli"
#if PANDA_FEATURE_WIND
#include "panda/wind.hlsli"
#endif
#include "panda/season.hlsli"
#include "panda/flora.hlsli"

// How far from the camera a falling leaf is drawn, per meter of its length: it goes out while it
// is still a pixel or two of the picture — farther it would twinkle. The leaves go out one by one
// over the last third of it, each at a distance of its own.
static const float RANGE_PER_METER = 500.0;
// How fast the wind carries a leaf at the full strength of the wind and its mean energy (m/s), and
// how far from where it would fall it may take it (m).
static const float DRIFT_SPEED = 3.0;
static const float DRIFT_REACH = 20.0;
// The leaves are born through the ball of the crown up to this share of its radii: the cards of a
// crown reach past their leaves.
static const float BORN_WITHIN = 0.8;
// The width of a blade against its length.
static const float WIDTH = 0.7;

struct VSInput {
    float3 position : POSITION; // the quad: x and y in [-0.5, 0.5]
    float2 texCoord : TEXCOORD0;
    float3 normal : NORMAL;
    float4 color : COLOR0;
    float light : TEXCOORD1;
    uint id : TEXCOORD2;
    uint instanceId : PANDA_PARTICLE_ID;
};

struct VSOutput {
    float4 position : SV_POSITION;
    float3 worldPos : TEXCOORD0;
    float3 bladeNormal : TEXCOORD1; // of the plane of the blade
    float3 bladeAcross : TEXCOORD2; // the unit direction across it: the blade is bent about its midrib
    float2 blade : TEXCOORD3;       // the place on the blade: x across, y from the stalk to the tip, −1..1
    nointerpolation float3 leafColor : TEXCOORD4;
};

VSOutput main(VSInput input) {
    VSOutput output;
    // A particle that carries no leaf: all its corners at one point out of the view.
    output.position = float4(2.0, 2.0, 2.0, 1.0);
    output.worldPos = float3(0.0, 0.0, 0.0);
    output.bladeNormal = float3(0.0, 1.0, 0.0);
    output.bladeAcross = float3(1.0, 0.0, 0.0);
    output.blade = input.position.xy * 2.0;
    output.leafColor = float3(0.0, 0.0, 0.0);
    if (seasonal == 0u) { return output; }

    // The tree: the emitter stands in the middle of its crown, over the place the tree stands at.
    // Its X is the size of the tree (the emitter is not scaled across), its Y the height of the
    // crown against its width.
    const ParticleRecord record = particleRecord(input.instanceId / max(particleMode.x, 1u));
    const float3 axisX = float3(record.source0.x, record.source1.x, record.source2.x);
    const float3 axisY = float3(record.source0.y, record.source1.y, record.source2.y);
    const float3 axisZ = float3(record.source0.z, record.source1.z, record.source2.z);
    const float3 middle = float3(record.source0.w, record.source1.w, record.source2.w);

    // How fast the tree sheds at its year: a grove does not shed in step.
    float shareB;
    const float shedding = seasonShedding(frac(seasonTreeYear(middle.xz)), shareB);
    if (shedding <= 0.0) { return output; }
    const Particle particle = particleOf(input.instanceId);
    if (!particle.alive) { return output; }
    const uint key = particle.key;
    // This particle carries a leaf of the tree, or none; the leaf is of color B by the share of
    // those among the leaves that fall now.
    if (particleRandom(key, 16u) >= shedding) { return output; }
    const float3 leafColor = (particleRandom(key, 17u) < shareB ? seasonColorB.rgb : seasonColorA.rgb) *
                             (0.8 + 0.4 * particleRandom(key, 18u));

    // Where it left the crown: evenly through the ball — a direction even over the sphere, a
    // distance by the cube root.
    const float y = particleRandom(key, 19u) * 2.0 - 1.0;
    const float angle = particleRandom(key, 20u) * 6.2831853;
    const float ring = sqrt(max(1.0 - y * y, 0.0));
    const float3 inBall = float3(ring * cos(angle), y, ring * sin(angle)) *
                          (BORN_WITHIN * particleShape.y * pow(particleRandom(key, 21u), 1.0 / 3.0));
    float3 place = middle + axisX * inBall.x + axisY * inBall.y + axisZ * inBall.z;

    // Down at the steady speed of a thing the air holds.
    const float age = particle.age;
    place.y -= lerp(0.9, 1.5, particleRandom(key, 22u)) * age;

    // It rocks from side to side as it goes and wanders off: two swings across each other, of
    // lengths of their own, from nothing at the twig; a swing lifts the leaf a little at its ends.
    const float sway = age * lerp(1.6, 2.6, particleRandom(key, 23u)) + particleRandom(key, 24u) * 6.2831853;
    const float reach = lerp(0.25, 0.6, particleRandom(key, 25u)) * saturate(age / 1.2);
    const float heading = particleRandom(key, 26u) * 6.2831853 + age * 0.5;
    const float2 swing = float2(cos(heading), sin(heading));
    place.xz += (swing * sin(sway) + float2(-swing.y, swing.x) * (0.6 * sin(sway * 0.43 + particleRandom(key, 27u) * 6.2831853))) * reach;
    place.y += 0.3 * reach * sin(sway) * sin(sway);

#if PANDA_FEATURE_WIND
    // The wind carries it — the farther, the longer it has been in the air; faster in a gust.
    [branch]
    if (windStrength > 0.001) {
        const float gust = windGustEnergy(place.xz, windGustiness);
        const float drift = windStrength * DRIFT_SPEED * (0.4 + 1.2 * gust) * age;
        // Far in a gale, never past the reach.
        place.xz += sceneWind.xy * (DRIFT_REACH * (1.0 - exp(-drift / DRIFT_REACH)));
    }
#endif

    // The leaves go out with the distance one by one, each whole: a leaf that shrank to a part of
    // a pixel would flicker. A larger tree has larger leaves.
    const float leafLength = leafSize * length(axisX) * lerp(0.75, 1.25, particleRandom(key, 28u));
    const float range = RANGE_PER_METER * leafLength * lerp(0.65, 1.0, particleRandom(key, 29u));
    const float3 toCamera = cameraPosition.xyz - place;
    if (dot(toCamera, toCamera) > range * range) { return output; }

    // The blade lies along a level line that slowly turns, and rolls about it: most leaves rock
    // with their swings, the rest spin all the way down.
    const float3 along = normalize(float3(swing.x, 0.35 * sin(sway * 0.7), swing.y));
    const float3 level = normalize(cross(float3(0.0, 1.0, 0.0), along));
    const float3 upward = cross(along, level);
    const float roll = particleRandom(key, 30u) < 0.35 ? age * lerp(3.0, 8.0, particleRandom(key, 31u)) : 1.1 * sin(sway);
    const float3 across = level * cos(roll) + upward * sin(roll);

    // It comes out of the crown small and is small at the end of its life: no leaf pops.
    const float shown = saturate(age / 0.3) * saturate((particle.lifetime - age) / 0.3);
    const float halfLength = 0.5 * leafLength * shown;
    place += along * (output.blade.y * halfLength) + across * (output.blade.x * halfLength * WIDTH);

    output.position = mul(projViewMtx, float4(place, 1.0));
    output.worldPos = place;
    output.bladeNormal = cross(across, along);
    output.bladeAcross = across;
    output.leafColor = leafColor * instanceTint(middle.xz);
    return output;
}
