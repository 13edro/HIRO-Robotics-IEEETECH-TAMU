#ifndef HIRO_STATUS_H
#define HIRO_STATUS_H

#include <HIRO.h>

// Call once from setup(), instead of hiro.begin().
// Returns true after Button A and successful neutral stance setup.
bool startup_blue(HIRO &hiro);

// Call after a successful startup. These do not move the robot.
void idle_green();
void active_green();
void error_red();

#endif
