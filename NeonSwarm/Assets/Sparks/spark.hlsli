// The fields of the sparks, for both stages.
cbuffer MATERIAL_FIELDS {
    float glow;     // how many times brighter than its color a spark is
    float drag;     // how fast the air brakes it (1/s)
    float trail;    // how long its streak is: what it flies in so many seconds
    float lift;     // how much of its way may go up: 0 keeps the sparks at the height of the blast
    float everyWay; // 1: out over the floor in every way, 0: as the cone of the emitter says
    uint alphaMode;
    uint doubleSided;
};
