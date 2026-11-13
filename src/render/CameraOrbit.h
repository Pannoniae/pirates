#ifndef RENDER_CAMERAORBIT_H
#define RENDER_CAMERAORBIT_H

// Places the camera at distance from a target point, swung round by heading and tilted by pitch from the vertical
// (heading units), then PlaceCamera with the camera's angles (heading, pitch, roll) and field of view.
void OrbitCamera(int targetX, int targetY, int targetZ, int heading, int pitch, int distance, int roll, int fov);
// The same through PlaceCameraTenths.
void OrbitCameraAlt(int targetX, int targetY, int targetZ, int heading, int pitch, int distance, int roll, int fov);

// One step of turning from current toward target at a rate that speeds up by acceleration, up to maxRate, and slows
// down in time not to overshoot; a difference below deadZone is no turn. Returns the new rate (signed), which the
// caller adds to current. Works on headings or on any other quantity.
int StepTurnRate(int current, int target, int rate, int acceleration, int maxRate, int deadZone);

#endif
