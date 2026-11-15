#pragma once

#include <array>

// What there is to see in each view of the stage, in the order of the views of the world.
struct Stop {
    const char *title;
    const char *caption;
};

inline constexpr std::array<Stop, 7> STOPS = {{
    {"The stage", "Drag to look around. The arrows go from thing to thing."},
    {"Roughness", "Plastic and gold, from a mirror to chalk."},
    {"Materials", "Chrome, copper, steel, ceramic, paint, rubber and a glowing ball."},
    {"Glass", "Clear, tinted and frosted: what is behind shows through."},
    {"Lamps", "A point light and two spots, each with shadows of its own."},
    {"Shadows", "Sharp at the foot of a thing, softer the higher it stands."},
    {"Models", "glTF files as they come, with their textures."},
}};

inline constexpr std::array<const char *, 3> LIGHTS = {"Day", "Evening", "Studio"};
