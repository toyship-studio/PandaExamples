#include "Controls.h"

#include "UI/TouchStick.h"

#include <math.h>

static float axis(BBKey negative, BBKey negative_arrow, BBKey positive, BBKey positive_arrow) {
    float value = 0;
    if (bamboo_input_is_key_pressed(negative) || bamboo_input_is_key_pressed(negative_arrow)) {
        value -= 1;
    }
    if (bamboo_input_is_key_pressed(positive) || bamboo_input_is_key_pressed(positive_arrow)) {
        value += 1;
    }
    return value;
}

Controls controls_read(void) {
    Controls controls = {
        .right = axis(BB_KEY_A, BB_KEY_LEFT, BB_KEY_D, BB_KEY_RIGHT),
        .ahead = axis(BB_KEY_S, BB_KEY_DOWN, BB_KEY_W, BB_KEY_UP),
        .jump = bamboo_input_is_key_just_pressed(BB_KEY_SPACE),
    };
    const TouchStick stick = touch_stick_read();
    controls.right += stick.right;
    controls.ahead += stick.ahead;
    controls.jump |= stick.tapped;

    // Along a diagonal as fast as along an axis.
    const float length = hypotf(controls.right, controls.ahead);
    if (length > 1) {
        controls.right /= length;
        controls.ahead /= length;
    }
    return controls;
}
