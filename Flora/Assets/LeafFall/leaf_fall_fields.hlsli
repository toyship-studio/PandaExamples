// The fields of the fall of the leaves: both stages of the shader declare the block through this
// file. A fall material names the crown material of its species as its parent and takes from it
// what the two share by name — the year of the leaves (the season fields), how a leaf takes the
// light, the cutout that draws it with the world —; the size of a leaf is its own.
cbuffer MATERIAL_FIELDS {
    uint alphaMode; // the crown's: 1, cut out — the leaves are drawn with the world
    uint doubleSided;
    float metallicFactor;
    float roughnessFactor;
    float translucency; // the share of the sun that comes through a blade from behind
    // The wind and the year of the world: system fields, the engine sets them.
    float windStrength;
    float windGustiness;
    float seasonPhase;
    // The year of the leaves of the crown (panda/season.hlsli: their meaning is written in the
    // engine's panda/fields/veg_crown.hlsli).
    uint seasonal;
    float seasonLeafOutStart;
    float seasonLeafOutEnd;
    float seasonTurnStart;
    float seasonTurnEnd;
    float seasonTurnLength;
    float seasonColorBShare;
    float seasonHoldA;
    float seasonHoldB;
    float seasonHoldSpread;
    float seasonTreeSpread;
    float4 seasonColorA; // @color
    float4 seasonColorB; // @color
    // The length of a falling leaf at the size of the model, m: the physical leaf of the species
    // (Tools/make_terrain.py writes it from the recipe of the species).
    float leafSize;
};
