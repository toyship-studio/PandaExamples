// Where the camera looks: "ahead" of the player is ahead of it.

#ifndef MARBLE_FOLLOW_CAMERA_H
#define MARBLE_FOLLOW_CAMERA_H

// Degrees: 0 along -z, 90 to the left of it.
float follow_camera_heading(void);

// The marble was put somewhere else: the camera is there at once.
void follow_camera_jump(void);

#endif
