/**
 * @file Enums.h
 * @brief Enumerations used in the elevator simulation.
 * @author Eric Hobson
 */

#ifndef ENUMS_H
#define ENUMS_H

enum ElevatorDirection { UP = 1, STOP = 0, DOWN = -1 };

enum ElevatorState {
  IDLE = 0,
  MOVING_TO_PICKUP = 1,
  MOVING = 2,
  ARRIVED = 3,
  EMERGENCY = 4,
  EMERGENCY_MOVING = 5
};

enum DoorState {
  DOORS_CLOSED = 0,
  DOORS_OPENING = 1,
  DOORS_OPEN = 2,
  DOORS_CLOSING = 3
};

#endif // ENUMS_H
