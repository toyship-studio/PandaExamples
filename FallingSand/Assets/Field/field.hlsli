// What both stages of the field know: the fields of its material. The game writes the first two
// while it plays (Scripts/FallingSand/src/screen), the rest is chosen in the inspector.
cbuffer MATERIAL_FIELDS {
    float4 window;    // x, y: the grain in the middle of the window, z: the grains in half of its height
    float4 brush;     // x, y: the grain under the mouse, z: how far the brush reaches; zero — no ring
    float4 ringColor; // @color
    float4 deep;      // @color
    float glow;
};

static const float2 GRAINS = float2(480.0, 272.0);
