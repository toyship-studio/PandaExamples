// What both stages of the floor know: the fields of its material and how a point of it is moved.
//
// The game writes the fields while it plays (Scripts/NeonSwarm/src/effects/Floor.zig): a shock is
// a wave that runs out from a blast, a dent is what lies on the sheet for as long as it is there.
cbuffer MATERIAL_FIELDS {
    float4 groundColor; // @color
    float4 lineColor;   // @color
    float4 crestColor;  // @color
    float lineGlow;
    float clock;    // the time of the game, in seconds
    float4 shock0;  // x, y: where on the floor, z: when, w: how strong (m)
    float4 shock1;
    float4 shock2;
    float4 shock3;
    float4 shock4;
    float4 shock5;
    float4 shock6;
    float4 shock7;
    float4 shock8;
    float4 shock9;
    float4 shock10;
    float4 shock11;
    float4 walls;   // x, y: from the middle to the walls (m); the sheet is held flat there
    float4 dent0;   // x, y: where on the floor, z: how wide (m), w: how much of the way things go to it
    float4 dent1;
    float4 dent2;
    float4 dent3;
    float4 dent4;
};

static const float SHOCK_SPEED = 15.0; // m/s
static const float SHOCK_WIDTH = 1.5;  // m
static const float SHOCK_LIFE = 1.8;   // s

// How far the point of the floor that lies at `rest` is moved: x and z along the floor, y down — a
// wave that rose would hide what stands on it.
float3 floorBend(float2 rest) {
    const float4 shocks[12] = {shock0, shock1, shock2, shock3, shock4, shock5, shock6, shock7, shock8, shock9, shock10, shock11};
    const float4 dents[5] = {dent0, dent1, dent2, dent3, dent4};
    float3 moved = float3(0.0, 0.0, 0.0);
    for (int i = 0; i < 12; ++i) {
        const float age = clock - shocks[i].z;
        const float2 away = rest - shocks[i].xy;
        const float distance = length(away);
        const float behind = (distance - SHOCK_SPEED * age) / SHOCK_WIDTH;
        const float alive = age >= 0.0 && age < SHOCK_LIFE ? 1.0 - age / SHOCK_LIFE : 0.0;
        const float wave = shocks[i].w * exp(-behind * behind) * alive * alive;
        moved.xz += away * (wave / max(distance, 0.3));
        moved.y -= 0.5 * abs(wave);
    }
    for (int j = 0; j < 5; ++j) {
        const float2 toward = dents[j].xy - rest;
        const float width = max(dents[j].z, 0.01);
        const float share = dents[j].w * exp(-dot(toward, toward) / (width * width));
        moved.xz += toward * share;
        moved.y -= share * width;
    }
    const float2 inside = walls.xy - abs(rest);
    return moved * smoothstep(0.0, 3.0, min(inside.x, inside.y));
}
