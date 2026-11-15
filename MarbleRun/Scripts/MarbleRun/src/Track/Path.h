// The way along the track: a row of points of the world, laid by the tool that made the track. The
// camera learns from it where the track goes, and the level how deep the marble has fallen.
//
// A place on the path is a number of its points: 2.5 is half way from the third to the fourth.

#ifndef MARBLE_PATH_H
#define MARBLE_PATH_H

#include <PandaScript.h>

// The place nearest to a position.
float path_nearest(BBVec3 position);
BBVec3 path_at(float place);

// Where the path goes from a place to the one `ahead` further on, in degrees: 0 is along -z, 90 to
// the left of it.
float path_heading(float place, float ahead);

#endif
