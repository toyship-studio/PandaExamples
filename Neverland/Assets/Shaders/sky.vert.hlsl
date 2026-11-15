// The sky of Neverland (sky.frag.hlsl tells what it shows).
#include "panda/sky.hlsli"

SkyPixel main(SkyVertex input) {
    return skyVertex(input);
}
