// How the screens look: the colors, the letters, the plates and the buttons.

#ifndef MARBLE_STYLE_H
#define MARBLE_STYLE_H

#include <PandaScript.h>

static const PUColor WHITE = {1, 1, 1, 1};
static const PUColor INK = {0.13f, 0.15f, 0.27f, 1};
static const PUColor PALE_INK = {0.13f, 0.15f, 0.27f, 0.55f};
static const PUColor GLASS = {0.09f, 0.11f, 0.24f, 0.42f};
static const PUColor PAPER = {1, 1, 1, 0.94f};
static const PUColor CORAL = {0.96f, 0.38f, 0.33f, 1};
static const PUColor MIST = {0.88f, 0.9f, 0.95f, 1};

PULabel *style_label(const char *text, float size, PUFontWeight weight, PUColor color);

// The ground of a view: its color and its round corners.
void style_plate(PUView *view, PUColor color, float radius);

PUButton *
style_button(const char *title, float size, PUColor fill, PUColor text, PUButtonCallback pressed);

#endif
