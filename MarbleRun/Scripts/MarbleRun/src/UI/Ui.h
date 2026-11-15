// What the screens of the game are written with. C has no destructors: a reference to a view, a
// color of the interface, an animation are released by hand. These few lines keep a screen about
// the screen.

#ifndef MARBLE_UI_H
#define MARBLE_UI_H

#include <PandaScript.h>

// Adds a view to another one. Both are references to any class of views.
#define ui_add(parent, view)                                                                       \
    pandaui_view_add_subview(pandaui_as_view(parent), pandaui_as_view(view))

// Lets go of the reference a view was made with: what holds the view — its superview, the window —
// keeps it alive from here.
#define ui_release(view) pandaui_view_release(pandaui_as_view(view))

// Adds a view that was just made and lets go of it: the parent is its only owner.
#define ui_give(parent, view) ui_give_view(pandaui_as_view(parent), pandaui_as_view(view))
void ui_give_view(PUView *parent, PUView *view);

// The text of a label, written as printf writes it.
void ui_print(PULabel *label, const char *format, ...) PANDA_PRINTF(2, 3);

// A view over the whole of its parent that lets the pointer through to what is under it.
PUView *ui_layer(void);

// Places a view by the edges of its parent; NAN leaves an edge free.
void ui_pin(PUView *view, float left, float top, float right, float bottom);

// Runs `change` animated, `after` seconds from now.
void ui_animate(PUView *view, float seconds, float after, void (*change)(void *view));
void ui_spring(PUView *view, float after, void (*change)(void *view));
// Runs it at once, also inside another animation.
void ui_at_once(PUView *view, void (*change)(void *view));

#endif
