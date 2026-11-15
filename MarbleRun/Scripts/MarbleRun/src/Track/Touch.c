#include "Touch.h"

static Touch *first;

void touch_add(Touch *touch) {
    touch->next = first;
    first = touch;
}

void touch_remove(Touch *touch) {
    for (Touch **link = &first; *link != NULL; link = &(*link)->next) {
        if (*link == touch) {
            *link = touch->next;
            return;
        }
    }
}

void touch_tell(BBEntityHandle sensor, BBEntityHandle marble) {
    for (Touch *touch = first; touch != NULL; touch = touch->next) {
        if (touch->sensor == sensor) {
            touch->touched(touch->self, marble);
            return;
        }
    }
}
