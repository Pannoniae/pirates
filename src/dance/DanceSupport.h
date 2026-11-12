#ifndef DANCE_DANCESUPPORT_H
#define DANCE_DANCESUPPORT_H

class Reflection;
class SceneModel;

// Plays one animation of the dance (an id in dance_intro_camera.kfm below 70, in dance_outro_camera.kfm from 70) with
// that file's camera: draws the ballroom, and the player and the daughter where they have the animation, every frame
// until it ends, the ballroom mirrored in the floor. False when the player skipped it (a key, a click, or quitting).
bool PlayDanceCamera(int animation, SceneModel* player, SceneModel* daughter, SceneModel* ballroom,
                     Reflection* floorReflection);

#endif
