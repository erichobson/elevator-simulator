/**
 * @file Elevator.cpp
 * @brief Implementation file for the Elevator class.
 * @author Eric Hobson
 */

/* Logging Macros */
#define DEBUG_LOG(msg) qDebug() << "[DEBUG]" << __FUNCTION__ << ":" << msg

#include "Elevator.h"

#include <QDebug>
#include <QTimer>
#include <algorithm>

#include "ElevatorControlSystem.h"
#include "Enums.h"

/**
 * @brief Constructs a new Elevator object.
 * @param id The unique identifier of the elevator.
 * @param controlSystem Pointer to the ElevatorControlSystem managing this
 * elevator.
 * @param numFloors The total number of floors the elevator can access.
 * @param parent Pointer to the parent QObject.
 */
Elevator::Elevator(int id, ElevatorControlSystem *controlSystem, int numFloors,
                   QObject *parent)
    : QObject(parent), id(id), currentFloor(1), state(ElevatorState::IDLE),
      doorState(DoorState::DOORS_CLOSED), direction(ElevatorDirection::STOP),
      numFloors(numFloors), requestHelp(false), overloadTriggered(false),
      lightSensorTriggered(false), lightSensorTriggeredCount(0),
      controlSystem(controlSystem),
      floorButtons(numFloors + 1, false) // Floors are 1-indexed
{
  // Initialize timers
  doorOpenTimer = new QTimer(this);
  doorOpeningTimer = new QTimer(this);
  doorClosingTimer = new QTimer(this);

  // Connect timers to slots
  connect(doorOpenTimer, &QTimer::timeout, this, &Elevator::startClosingDoors);
  connect(doorOpeningTimer, &QTimer::timeout, this, &Elevator::doorsOpened);
  connect(doorClosingTimer, &QTimer::timeout, this, &Elevator::doorsClosed);

  DEBUG_LOG(QString("Elevator %1 initialized with %2 floors.")
                .arg(id)
                .arg(numFloors));
}

/**
 * @brief Gets the unique identifier of the elevator.
 * @return Elevator ID.
 */
int Elevator::getId() const { return id; }

/**
 * @brief Gets the current floor of the elevator.
 * @return Current floor number.
 */
int Elevator::getCurrentFloor() const { return currentFloor; }

/**
 * @brief Gets the current state of the elevator.
 * @return Elevator state (ElevatorState).
 */
int Elevator::getState() const { return state; }

/**
 * @brief Gets the current door state of the elevator.
 * @return Door state (DoorState).
 */
int Elevator::getDoorState() const { return doorState; }

/**
 * @brief Gets the current direction of the elevator.
 * @return Elevator direction (ElevatorDirection).
 */
int Elevator::getDirection() const { return direction; }

/**
 * @brief Determines the next destination floor based on pending requests.
 * @return Next destination floor number, or -1 if no pending destinations.
 *
 * This function checks the floors in the direction the elevator is moving for
 * any pending floor button presses or pickup requests. If found, it returns the
 * floor number. Otherwise, it returns -1 to indicate no pending destinations.
 */
int Elevator::getNextDestination() const {
  if (direction == ElevatorDirection::UP) {
    for (int i = currentFloor + 1; i <= numFloors; ++i) {
      if (floorButtons[i] || isPickupFloor(i)) {
        return i;
      }
    }
  } else if (direction == ElevatorDirection::DOWN) {
    for (int i = currentFloor - 1; i >= 1; --i) {
      if (floorButtons[i] || isPickupFloor(i)) {
        return i;
      }
    }
  }
  return -1; // Indicate no pending destination
}

/**
 * @brief Checks if a help request is currently active.
 * @return True if help is requested; otherwise false.
 */
bool Elevator::getRequestHelpStatus() const { return requestHelp; }

/**
 * @brief Checks if the overload sensor is triggered.
 * @return True if overload is triggered; otherwise false.
 */
bool Elevator::getOverloadTriggeredStatus() const { return overloadTriggered; }

/**
 * @brief Checks if the light sensor is triggered.
 * @return True if light sensor is triggered; otherwise false.
 */
bool Elevator::getLightSensorTriggeredStatus() const {
  return lightSensorTriggered;
}

/**
 * @brief Adds a pickup request to the elevator's pending requests and initiates
 * movement if idle.
 * @param floor The floor where the pickup is requested.
 * @param requestDirection The direction of the pickup request
 * (ElevatorDirection).
 *
 * This function adds a pickup request to the elevator's queue. If the elevator
 * is idle and doors are closed, it sets the direction and state to start moving
 * towards the pickup floor.
 */
void Elevator::addPickupRequest(int floor, int requestDirection) {
  // Add the pickup request to pending requests
  ElevatorRequest request = {floor, requestDirection, true};
  pendingRequests.push_back(request);
  DEBUG_LOG(
      QString("Elevator %1 received pickup request at floor %2, direction %3.")
          .arg(id)
          .arg(floor)
          .arg(requestDirection));

  // Start moving towards the pickup floor if elevator is idle and doors are
  // closed
  if (state == ElevatorState::IDLE && doorState == DoorState::DOORS_CLOSED) {
    // Set the direction based on the pickup floor
    if (currentFloor < floor) {
      direction = ElevatorDirection::UP;
    } else if (currentFloor > floor) {
      direction = ElevatorDirection::DOWN;
    } else { // currentFloor == floor
      direction = static_cast<ElevatorDirection>(requestDirection);
    }

    DEBUG_LOG(
        QString("Elevator %1 setting direction to %2 to reach pickup floor %3.")
            .arg(id)
            .arg(direction)
            .arg(floor));

    // Update state and emit status change
    state = ElevatorState::MOVING_TO_PICKUP;
    emit elevatorStatusChanged(this);

    // Start moving after a short delay to simulate movement time
    QTimer::singleShot(1000, this, &Elevator::move);
  }
}

/**
 * @brief Simulates pressing the open door button inside the elevator.
 *
 * Handles the logic for when the open door button is pressed, including
 * stopping door closing, reopening doors, and extending the door open time.
 */
void Elevator::openDoorButton() {
  DEBUG_LOG(QString("Elevator %1 open door button pressed.").arg(id));
  emit openButtonPressed(this);

  if (doorState == DoorState::DOORS_CLOSING) {
    // Cancel door closing
    doorClosingTimer->stop();

    // Reopen doors
    doorState = DoorState::DOORS_OPENING;
    emit elevatorStatusChanged(this);

    // Start door opening timer (3 seconds)
    doorOpeningTimer->start(3000); // Re-opens doors
    return;
  }

  // If doors are opening or open, reset the door open timer to 5 seconds
  if (doorState == DoorState::DOORS_OPEN ||
      doorState == DoorState::DOORS_OPENING) {
    // Reset the door open timer to 5 seconds
    doorOpenTimer->stop();
    doorOpenTimer->start(5000);
    return;
  }

  // If doors are closed and elevator is idle or arrived at a floor
  if (state == ElevatorState::ARRIVED || state == ElevatorState::IDLE) {
    // Open the doors
    doorState = DoorState::DOORS_OPENING;
    emit elevatorStatusChanged(this);

    // Start door opening timer (3 seconds)
    doorOpeningTimer->start(3000);
    return;
  }

  DEBUG_LOG(QString("Elevator %1 cannot open doors while moving.").arg(id));
}

/**
 * @brief Simulates pressing the close door button inside the elevator.
 *
 * Handles the logic for when the close door button is pressed, including
 * stopping door opening and initiating door closing.
 */
void Elevator::closeDoorButton() {
  DEBUG_LOG(QString("Elevator %1 close door button pressed.").arg(id));
  emit closeButtonPressed(this);

  if (doorState == DoorState::DOORS_OPEN ||
      doorState == DoorState::DOORS_OPENING) {
    // Cancel door opening and open timers
    doorOpeningTimer->stop();
    doorOpenTimer->stop();

    // Start closing doors immediately
    startClosingDoors();
    return;
  }

  DEBUG_LOG(
      QString("Elevator %1 doors are already closed or closing.").arg(id));
}

/**
 * @brief Toggles the light sensor state (simulating obstacle detection).
 *
 * Simulates the light sensor being triggered or reset, emitting the appropriate
 * signals and updating the elevator status.
 */
void Elevator::setLightSensorTriggered() {
  lightSensorTriggered = !lightSensorTriggered;
  emit lightSensorSignal(this);
  emit elevatorStatusChanged(this);
  DEBUG_LOG(QString("Elevator %1 light sensor %2.")
                .arg(id)
                .arg(lightSensorTriggered ? "triggered" : "reset"));
}

/**
 * @brief Toggles the overload sensor state (simulating elevator overload).
 *
 * Simulates the overload sensor being triggered or reset, emitting the
 * appropriate signals and updating the elevator status. If the overload is
 * cleared and doors are open, it attempts to close the doors immediately.
 */
void Elevator::setOverloadTriggered() {
  overloadTriggered = !overloadTriggered;
  emit overloadSensorSignal(this);
  emit elevatorStatusChanged(this);
  DEBUG_LOG(QString("Elevator %1 overload sensor %2.")
                .arg(id)
                .arg(overloadTriggered ? "triggered" : "reset"));

  if (!overloadTriggered && doorState == DoorState::DOORS_OPEN) {
    // Overload cleared, attempt to close doors immediately
    startClosingDoors();
  }
}

/**
 * @brief Toggles the help request status.
 *
 * Simulates a passenger pressing or releasing the help button, emitting the
 * appropriate signals and updating the elevator status.
 */
void Elevator::setRequestHelp() {
  requestHelp = !requestHelp;
  emit requestHelpSignal(this);
  emit elevatorStatusChanged(this);
  DEBUG_LOG(QString("Elevator %1 help request %2.")
                .arg(id)
                .arg(requestHelp ? "activated" : "deactivated"));
}

/**
 * @brief Handles emergency situations such as fire or power outages.
 * @param eventFloor The floor where the emergency event occurred.
 * @param findSafeFloor True if a safe floor needs to be found (e.g., during a
 * fire).
 *
 * This function determines the elevator's actions during an emergency event.
 * If a safe floor needs to be found, it computes the closest safe floor to move
 * to. The elevator transitions to EMERGENCY or EMERGENCY_MOVING state
 * accordingly. It clears all pending requests and updates the elevator's state.
 */
void Elevator::handleEmergency(int eventFloor, bool findSafeFloor) {
  DEBUG_LOG(QString("Elevator %1 received emergency event at floor %2.")
                .arg(id)
                .arg(eventFloor));

  // Determine the target floor (safe floor for fire, current floor for power
  // outage)
  int targetFloor = currentFloor;
  if (findSafeFloor) {
    targetFloor = findClosestSafeFloor(eventFloor);
    if (targetFloor == -1) {
      DEBUG_LOG(
          QString(
              "Elevator %1 no safe floor found, staying at current floor %2.")
              .arg(id)
              .arg(currentFloor));
      targetFloor =
          currentFloor; // Stay at the current floor if no safe floor is found
    } else {
      DEBUG_LOG(QString("Elevator %1 moving to closest safe floor %2.")
                    .arg(id)
                    .arg(targetFloor));
    }
  }

  // Emit appropriate event signal
  if (findSafeFloor) {
    emit fireEventReceived(this);
  } else {
    emit powerOutageEventReceived(this);
  }

  // Set state to EMERGENCY_MOVING if not already at the target floor
  if (currentFloor != targetFloor) {
    state = ElevatorState::EMERGENCY_MOVING;

    // Determine direction
    if (currentFloor < targetFloor) {
      direction = ElevatorDirection::UP;
    } else {
      direction = ElevatorDirection::DOWN;
    }

    DEBUG_LOG(QString("Elevator %1 setting direction to %2 towards floor %3.")
                  .arg(id)
                  .arg(direction)
                  .arg(targetFloor));
  } else {
    state = ElevatorState::EMERGENCY;
    DEBUG_LOG(QString("Elevator %1 already at target floor %2.")
                  .arg(id)
                  .arg(currentFloor));
  }

  // Clear all pending requests
  pendingRequests.clear();
  std::fill(floorButtons.begin(), floorButtons.end(), false);

  emit elevatorStatusChanged(this);

  // Start moving towards the target floor (if necessary)
  if (state == ElevatorState::EMERGENCY_MOVING) {
    QTimer::singleShot(1000, this, [=]() { moveToTargetFloor(targetFloor); });
  } else {
    // Open doors if closed
    if (doorState != DoorState::DOORS_OPEN) {
      doorState = DoorState::DOORS_OPENING;
      emit elevatorStatusChanged(this);

      DEBUG_LOG(QString("Elevator %1 doors opening at floor %2.")
                    .arg(id)
                    .arg(currentFloor));

      QTimer::singleShot(2000, this, &Elevator::doorsOpened);
    }
  }
}

/**
 * @brief Processes a help request received from the control system.
 *
 * This function simulates a delay before emitting a help response, to mimic the
 * time taken for a passenger to respond to a help request. After the delay, it
 * emits signals to update the help request status and indicate whether help was
 * requested.
 */
void Elevator::receiveHelpRequest() {
  QTimer::singleShot(3000, this, [this]() {
    // Emit a signal to update the help request status
    emit helpRequestStatusUpdate(this, requestHelp);

    // If help is requested, emit a signal indicating help response received
    if (requestHelp) {
      emit helpResponseReceived(this);
      DEBUG_LOG(QString("Elevator %1 help response received.").arg(id));
    } else {
      DEBUG_LOG(
          QString("Elevator %1 help request ignored by passenger.").arg(id));
    }
  });
}

/**
 * @brief Processes a passenger's floor selection inside the elevator.
 * @param floor The floor selected by the passenger.
 *
 * This function handles the event when a passenger selects a floor inside the
 * elevator. It updates the floor buttons, sets the elevator's direction, and
 * updates the elevator's state.
 */
void Elevator::passengerSelectedFloor(int floor) {
  if (floor >= 1 && floor <= numFloors) {
    // Register the floor button press
    floorButtons[floor] = true;
    DEBUG_LOG(
        QString("Elevator %1 floor %2 button pressed.").arg(id).arg(floor));

    // Emit signal indicating a passenger selected a floor
    emit passengerSelectedFloorSignal(this, floor);

    // Set direction based on the passenger's destination
    if (floor > currentFloor) {
      direction = ElevatorDirection::UP;
      DEBUG_LOG(
          QString("Elevator %1 direction set to UP after passenger selection.")
              .arg(id));
    } else if (floor < currentFloor) {
      direction = ElevatorDirection::DOWN;
      DEBUG_LOG(
          QString(
              "Elevator %1 direction set to DOWN after passenger selection.")
              .arg(id));
    } else {
      direction = ElevatorDirection::STOP;
      DEBUG_LOG(QString("Elevator %1 passenger selected current floor; "
                        "direction remains STOP.")
                    .arg(id));
    }

    // Update the elevator's state based on the new request
    updateState();
  } else {
    DEBUG_LOG(
        QString("Elevator %1 invalid floor selection: %2.").arg(id).arg(floor));
  }
}

/**
 * @brief Checks if the given floor is a pickup floor in the elevator's queue.
 * @param floor The floor to check.
 * @return True if the floor is a pickup floor; otherwise false.
 */
bool Elevator::isPickupFloor(int floor) const {
  // Check if there's a pickup request at this floor
  return std::any_of(pendingRequests.begin(), pendingRequests.end(),
                     [floor](const ElevatorRequest &req) {
                       return req.floor == floor && req.isPickup;
                     });
}

/**
 * @brief Determines if the elevator can pick up a passenger based on current
 * state and direction.
 * @param passengerFloor The floor where the passenger is waiting.
 * @param passengerDirection The direction the passenger wants to go
 * (ElevatorDirection).
 * @return True if the elevator can pick up the passenger; otherwise false.
 *
 * This function evaluates whether the elevator is able to pick up a passenger
 * waiting at a specific floor, considering the elevator's current state,
 * direction, and the passenger's desired direction.
 */
bool Elevator::canPickupPassenger(int passengerFloor,
                                  int passengerDirection) const {
  // Do not pick up passengers if the elevator is in emergency state
  if (state == ElevatorState::EMERGENCY ||
      state == ElevatorState::EMERGENCY_MOVING) {
    return false;
  }

  // Elevator is moving to a pickup
  if (state == ElevatorState::MOVING_TO_PICKUP) {
    // Only pick up passengers if they are in the same direction and on the way
    if (direction == passengerDirection &&
        ((direction == ElevatorDirection::UP &&
          passengerFloor >= currentFloor) ||
         (direction == ElevatorDirection::DOWN &&
          passengerFloor <= currentFloor))) {
      return true;
    } else {
      // Do not pick up passengers going in the opposite direction or behind
      return false;
    }
  }
  // Elevator is moving with passengers
  else if (state == ElevatorState::MOVING) {
    // Can pick up passengers going in the same direction and on the way
    if (direction == passengerDirection &&
        ((direction == ElevatorDirection::UP &&
          passengerFloor >= currentFloor) ||
         (direction == ElevatorDirection::DOWN &&
          passengerFloor <= currentFloor))) {
      return true;
    } else {
      return false;
    }
  }
  // Elevator is idle or arrived at a floor
  else if (state == ElevatorState::IDLE || state == ElevatorState::ARRIVED) {
    // Elevator can pick up any passenger
    return true;
  }

  // For other states, do not pick up passengers
  return false;
}

/**
 * @brief Sets whether an open door action is pending.
 * @param pending True if open door action is pending; otherwise false.
 *
 * This function updates the flag indicating whether an open door action is
 * pending, which will be processed at the appropriate time.
 */
void Elevator::setOpenDoorActionPending(bool pending) {
  openDoorActionPending = pending;
}

/**
 * @brief Sets whether a close door action is pending.
 * @param pending True if close door action is pending; otherwise false.
 *
 * This function updates the flag indicating whether a close door action is
 * pending, which will be processed at the appropriate time.
 */
void Elevator::setCloseDoorActionPending(bool pending) {
  closeDoorActionPending = pending;
}

/**
 * @brief Sets whether a help action is pending.
 * @param pending True if help action is pending; otherwise false.
 *
 * This function updates the flag indicating whether a help action is pending,
 * which will be processed at the appropriate time.
 */
void Elevator::setHelpActionPending(bool pending) {
  helpActionPending = pending;
}

/**
 * @brief Slot called when the doors have fully opened.
 *
 * Handles actions to be taken when the elevator doors have finished opening,
 * such as stopping timers, notifying of arrival, and setting door open
 * durations based on pending actions.
 */
void Elevator::doorsOpened() {
  // Stop any door timers before starting new ones
  doorOpenTimer->stop();
  doorClosingTimer->stop();
  doorOpeningTimer->stop();

  // Update door state and emit status change
  doorState = DoorState::DOORS_OPEN;
  emit elevatorStatusChanged(this);

  // Log if in emergency state
  if (state == ElevatorState::EMERGENCY ||
      state == ElevatorState::EMERGENCY_MOVING) {
    DEBUG_LOG(QString("All passengers have exited Elevator %1 at floor %2.")
                  .arg(id)
                  .arg(currentFloor));
  }

  // Notify control system (passenger boarding)
  emit arrivedAtFloor(this, currentFloor);

  // Determine door open duration
  int doorOpenDuration = 10000; // Default to 10s

  // Determine door open duration based on close door action
  if (closeDoorActionPending) {
    closeDoorActionPending = false;
    doorOpenDuration = 3000; // Doors will stay open for 3s
    emit closeButtonPressed(this);
    DEBUG_LOG(QString("Elevator %1 doors will stay open for 3 seconds due to "
                      "close door action.")
                  .arg(id));
  } else if (overloadTriggered) {
    // Doors stay open and retry closing after 5s if overloaded
    doorOpenDuration = 5000;
    DEBUG_LOG(
        QString(
            "Elevator %1 doors will stay open for 5 seconds due to overload.")
            .arg(id));
  } else {
    DEBUG_LOG(
        QString("Elevator %1 doors will stay open for 10 seconds.").arg(id));
  }

  // Start door open timer with the determined duration
  doorOpenTimer->start(doorOpenDuration);
}

/**
 * @brief Slot called when the doors have fully closed.
 *
 * Handles actions to be taken when the elevator doors have finished closing,
 * such as checking for obstacles using the light sensor, updating the door
 * state, and proceeding to the next state.
 */
void Elevator::doorsClosed() {
  // Stop any door timers to prevent them from triggering after doors are closed
  doorOpenTimer->stop();
  doorOpeningTimer->stop();
  doorClosingTimer->stop();

  // Check if the light sensor is triggered
  if (lightSensorTriggered) {
    lightSensorTriggeredCount++;
    if (lightSensorTriggeredCount >= 3) {
      emit elevatorStatusChanged(this);
      DEBUG_LOG(QString("Elevator %1 light sensor repeatedly triggered. "
                        "Maximum retries reached.")
                    .arg(id));

      // Simulate elevator warning (0 = light)
      emit displayWarning(this, 0);

      // Reset light sensor
      setLightSensorTriggered();

    } else {
      DEBUG_LOG(QString("Elevator %1 light sensor triggered during door "
                        "closing. Reopening doors.")
                    .arg(id));
      // Reopen doors
      doorState = DoorState::DOORS_OPENING;
      emit elevatorStatusChanged(this);

      // Start door opening timer (3 seconds)
      doorOpeningTimer->start(3000); // Re-opens doors
      return;
    }
  }

  // Reset light sensor trigger count
  lightSensorTriggeredCount = 0;

  // Update door state and emit status change
  doorState = DoorState::DOORS_CLOSED;
  emit elevatorStatusChanged(this);

  DEBUG_LOG(QString("Elevator %1 doors closed at floor %2.")
                .arg(id)
                .arg(currentFloor));

  // Proceed to next state
  updateState();
}

/**
 * @brief Initiates the door closing process.
 *
 * Handles the logic for starting to close the elevator doors, including checks
 * for overload conditions and pending open door actions.
 */
void Elevator::startClosingDoors() {
  // Check for overload condition
  if (overloadTriggered) {
    DEBUG_LOG(QString("Elevator %1 cannot close doors. Elevator is overloaded!")
                  .arg(id));

    // Simulate warning (1 = overload)
    emit displayWarning(this, 1);

    // Keep doors open and emit status change
    doorState = DoorState::DOORS_OPEN;
    emit elevatorStatusChanged(this);
    emit overloadSensorSignal(this);

    // Schedule another attempt to close doors after 5 seconds using
    // doorOpenTimer
    if (!doorOpenTimer->isActive()) {
      DEBUG_LOG(QString("Elevator %1 scheduling door closing attempt after "
                        "overload in 5 seconds.")
                    .arg(id));
      doorOpenTimer->start(5000); // Wait 5 seconds before reattempting
    } else {
      DEBUG_LOG(
          QString("Elevator %1 doorOpenTimer is already active.").arg(id));
    }
    return;
  }

  // Check for pending open door action
  if (openDoorActionPending) {
    openDoorActionPending = false;
    // Simulate pressing the open door button
    openDoorButton();
    return; // Do not proceed to close doors yet
  }

  DEBUG_LOG(QString("Elevator %1 starting to close doors at floor %2.")
                .arg(id)
                .arg(currentFloor));

  // Update door state and emit status change
  doorState = DoorState::DOORS_CLOSING;
  emit elevatorStatusChanged(this);

  // Stop any door timers before starting new ones
  doorOpeningTimer->stop();
  doorOpenTimer->stop();
  doorClosingTimer->stop();

  // Start door closing timer (3 seconds)
  doorClosingTimer->start(3000);
}

/**
 * @brief Updates the elevator's state based on current conditions.
 *
 * This function checks the elevator's current state and door status to
 * determine the next actions. It handles transitions between states such as
 * IDLE, MOVING, and ARRIVED, and initiates movement if necessary. The function
 * ensures that the elevator only updates its state when appropriate, and skips
 * updates if doors are not closed or if in an emergency state.
 */
void Elevator::updateState() {
  DEBUG_LOG(QString("Elevator %1 updating state. Current floor: %2, Direction: "
                    "%3, State: %4.")
                .arg(id)
                .arg(currentFloor)
                .arg(direction)
                .arg(state));

  // Skip state update if doors are not closed
  if (doorState != DoorState::DOORS_CLOSED) {
    DEBUG_LOG(
        QString("Elevator %1 doors are not closed. Skipping state update.")
            .arg(id));
    return;
  }

  // Skip state update if elevator is in EMERGENCY_MOVING state
  if (state == ElevatorState::EMERGENCY_MOVING) {
    DEBUG_LOG(
        QString(
            "Elevator %1 is in EMERGENCY_MOVING state. Skipping state update.")
            .arg(id));
    return;
  }

  // Check if there are any pending stops
  if (!hasPendingStops()) {
    DEBUG_LOG(QString("Elevator %1 has no pending stops. Now IDLE.").arg(id));
    state = ElevatorState::IDLE;
    direction = ElevatorDirection::STOP;
    emit elevatorStatusChanged(this);
    return;
  }

  // Handle state transitions from ARRIVED state
  if (state == ElevatorState::ARRIVED) {
    if (hasPendingStops()) {
      state = ElevatorState::MOVING;
      DEBUG_LOG(QString("Elevator %1 transitioning to MOVING state.").arg(id));
    } else {
      // No pending stops, set to IDLE
      state = ElevatorState::IDLE;
      direction = ElevatorDirection::STOP;
      emit elevatorStatusChanged(this);
      DEBUG_LOG(QString("Elevator %1 has no pending stops. Now IDLE.").arg(id));
      return;
    }
  }

  // Start moving if in MOVING state
  if (state == ElevatorState::MOVING) {
    DEBUG_LOG(QString("Elevator %1 starting to move.").arg(id));
    emit elevatorStatusChanged(this);
    QTimer::singleShot(1000, this, &Elevator::move);
  }
}

/**
 * @brief Moves the elevator one floor in the current direction or handles floor
 * stops.
 *
 * This function is responsible for moving the elevator towards its destination
 * floors. It checks if the elevator needs to stop at the current floor due to
 * floor button presses or pickup requests. It also handles help actions during
 * movement. The function recursively calls itself to continue moving until the
 * elevator reaches its destination.
 */
void Elevator::move() {
  // Ensure the elevator is in a state that allows movement
  if (state != ElevatorState::MOVING &&
      state != ElevatorState::MOVING_TO_PICKUP) {
    DEBUG_LOG(QString("Elevator %1 is not in MOVING or MOVING_TO_PICKUP state. "
                      "Skipping move.")
                  .arg(id));
    return;
  }

  // Check if the direction is valid
  if (direction == ElevatorDirection::STOP) {
    DEBUG_LOG(QString("Elevator %1 direction is STOP. Cannot move.").arg(id));
    return;
  }

  // Check if elevator needs to stop at the current floor
  if (floorButtons[currentFloor] || isPickupFloor(currentFloor)) {
    DEBUG_LOG(QString("Elevator %1 needs to stop at floor %2.")
                  .arg(id)
                  .arg(currentFloor));
    arriveAtFloor(currentFloor);
    return;
  }

  // Move one floor in the current direction
  if (direction == ElevatorDirection::UP && currentFloor < numFloors) {
    currentFloor++;
  } else if (direction == ElevatorDirection::DOWN && currentFloor > 1) {
    currentFloor--;
  } else {
    DEBUG_LOG(QString("Elevator %1 cannot move beyond floor limits.").arg(id));
    state = ElevatorState::IDLE;
    direction = ElevatorDirection::STOP;
    emit elevatorStatusChanged(this);
    return;
  }

  // Check for help action halfway for simulation purposes
  if (helpActionPending && currentFloor == numFloors / 2) {
    // Stop the elevator due to help request
    state = ElevatorState::EMERGENCY;
    direction = ElevatorDirection::STOP;

    emit helpButtonPressed(this);
    emit elevatorStatusChanged(this);
    emit connectToSafetyServices(this);

    DEBUG_LOG(QString("Elevator %1 stopped at floor %2 due to help request.")
                  .arg(id)
                  .arg(currentFloor));

    return; // Stop moving to handle emergency
  }

  DEBUG_LOG(
      QString("Elevator %1 moved to floor %2.").arg(id).arg(currentFloor));
  emit elevatorStatusChanged(this);

  // Continue moving after a short delay to simulate travel time
  QTimer::singleShot(1000, this, &Elevator::move);
}

/**
 * @brief Handles actions when the elevator arrives at a floor.
 * @param floor The floor number the elevator has arrived at.
 *
 * This function processes pickup requests and floor button presses for the
 * current floor. It updates the elevator's direction based on pickup requests,
 * clears any fulfilled requests, opens the doors, and updates the elevator's
 * state accordingly.
 */
void Elevator::arriveAtFloor(int floor) {
  DEBUG_LOG(QString("Elevator %1 arrived at floor %2.").arg(id).arg(floor));

  // Check for pickup requests at this floor
  auto pickupIt = std::find_if(pendingRequests.begin(), pendingRequests.end(),
                               [floor](const ElevatorRequest &req) {
                                 return req.floor == floor && req.isPickup;
                               });

  if (pickupIt != pendingRequests.end()) {
    // Update the elevator's direction to the request's direction
    direction = pickupIt->direction;
    DEBUG_LOG(QString("Elevator %1 direction updated to %2 after pickup.")
                  .arg(id)
                  .arg(direction == ElevatorDirection::UP ? "UP" : "DOWN"));
  }

  // Remove pickup requests for this floor
  pendingRequests.erase(
      std::remove_if(pendingRequests.begin(), pendingRequests.end(),
                     [floor](const ElevatorRequest &req) {
                       return req.floor == floor && req.isPickup;
                     }),
      pendingRequests.end());

  // Clear floor button if it's pressed
  if (floorButtons[floor]) {
    floorButtons[floor] = false;
    DEBUG_LOG(
        QString("Elevator %1 floor button %2 cleared.").arg(id).arg(floor));
  }

  // Open doors
  state = ElevatorState::ARRIVED;
  doorState = DoorState::DOORS_OPENING;
  emit elevatorStatusChanged(this);

  // Stop any door timers before starting new ones
  doorOpenTimer->stop();
  doorOpeningTimer->stop();
  doorClosingTimer->stop();

  // Start door opening timer (3 seconds)
  doorOpeningTimer->start(3000);
}

/**
 * @brief Checks if there are any pending stops above the current floor.
 * @return True if there are stops above; otherwise false.
 *
 * This function checks all floors above the current floor to determine if there
 * are any floor buttons pressed or pickup requests pending.
 */
bool Elevator::hasStopsAbove() const {
  for (int i = currentFloor + 1; i <= numFloors; ++i) {
    if (floorButtons[i] || isPickupFloor(i)) {
      return true;
    }
  }
  return false;
}

/**
 * @brief Checks if there are any pending stops below the current floor.
 * @return True if there are stops below; otherwise false.
 *
 * This function checks all floors below the current floor to determine if there
 * are any floor buttons pressed or pickup requests pending.
 */
bool Elevator::hasStopsBelow() const {
  for (int i = 1; i < currentFloor; ++i) {
    if (floorButtons[i] || isPickupFloor(i)) {
      return true;
    }
  }
  return false;
}

/**
 * @brief Checks if there are any pending stops, either floor buttons pressed or
 * pickup requests.
 * @return True if there are pending stops; otherwise false.
 *
 * This function checks if there are any floor buttons pressed or if there are
 * any pending pickup requests.
 */
bool Elevator::hasPendingStops() const {
  return std::any_of(floorButtons.begin(), floorButtons.end(),
                     [](bool selected) { return selected; }) ||
         !pendingRequests.empty();
}

/**
 * @brief Finds the closest safe floor during an emergency, avoiding a specified
 * floor.
 * @param floor The floor to avoid (e.g., the floor with a fire).
 * @return The closest safe floor number, or -1 if none found.
 *
 * This function searches upwards and downwards from the current floor to find
 * the closest floor that is not the specified floor.
 */
int Elevator::findClosestSafeFloor(int floor) const {
  // Search upwards and downwards from the current floor
  for (int offset = 0; offset <= numFloors; ++offset) {
    // Upward
    int floorUp = currentFloor + offset;
    if (floorUp <= numFloors && floorUp != floor) {
      return floorUp;
    }
    // Downward
    int floorDown = currentFloor - offset;
    if (floorDown >= 1 && floorDown != floor) {
      return floorDown;
    }
  }
  // No safe floor found
  return -1;
}

/**
 * @brief Moves the elevator to a specific target floor during an emergency.
 * @param targetFloor The floor to move to.
 *
 * This function moves the elevator towards the target floor, one floor at a
 * time, and updates the elevator's state and status as it moves.
 */
void Elevator::moveToTargetFloor(int targetFloor) {
  if (currentFloor == targetFloor) {
    // Arrived at target floor
    state = ElevatorState::EMERGENCY;
    direction = ElevatorDirection::STOP;

    // Open doors if not already open
    if (doorState != DoorState::DOORS_OPEN) {
      doorState = DoorState::DOORS_OPENING;
      emit elevatorStatusChanged(this);
      DEBUG_LOG(QString("Elevator %1 doors opening at floor %2.")
                    .arg(id)
                    .arg(currentFloor));
      QTimer::singleShot(2000, this, &Elevator::doorsOpened);
    }
    return;
  }

  // Move one floor towards the target floor
  if (direction == ElevatorDirection::UP && currentFloor < numFloors) {
    currentFloor++;
  } else if (direction == ElevatorDirection::DOWN && currentFloor > 1) {
    currentFloor--;
  } else {
    // Cannot move further
    DEBUG_LOG(QString("Elevator %1 cannot move towards target floor %2.")
                  .arg(id)
                  .arg(targetFloor));
    return;
  }

  DEBUG_LOG(
      QString("Elevator %1 moved to floor %2 while moving to target floor %3.")
          .arg(id)
          .arg(currentFloor)
          .arg(targetFloor));

  emit elevatorStatusChanged(this);

  // Continue moving towards target floor after a short delay
  QTimer::singleShot(1000, this, [=]() { moveToTargetFloor(targetFloor); });
}
