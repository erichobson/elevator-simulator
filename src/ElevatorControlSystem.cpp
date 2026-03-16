/**
 * @file ElevatorControlSystem.cpp
 * @brief Implementation file for the ElevatorControlSystem class.
 * @author Eric Hobson
 */

/* Logging Macros */
#define DEBUG_LOG(msg) qDebug() << "[DEBUG]" << __FUNCTION__ << ":" << msg

#include "ElevatorControlSystem.h"

#include <QDebug>
#include <QRandomGenerator>
#include <QTimer>
#include <climits>

#include "Elevator.h"
#include "Enums.h"

/**
 * @brief Gets the singleton instance of the ElevatorControlSystem.
 * @return Reference to the ElevatorControlSystem instance.
 */
ElevatorControlSystem &ElevatorControlSystem::getInstance() {
  static ElevatorControlSystem instance;
  return instance;
}

/**
 * @brief Constructs the ElevatorControlSystem object and sets up the simulation
 * timer.
 * @param parent Pointer to the parent QObject.
 */
ElevatorControlSystem::ElevatorControlSystem(QObject *parent)
    : QObject(parent), simulationTimer(new QTimer(this)), simulationTime(0),
      simulationTimeStep(1000), numFloors(0), powerOutageActive(false) {
  connect(simulationTimer, &QTimer::timeout, this,
          &ElevatorControlSystem::updateSimulationTime);
  DEBUG_LOG("ElevatorControlSystem initialized.");
}

/**
 * @brief Initializes the elevator control system with the specified number of
 * elevators and floors.
 * @param numElevators Number of elevators to create.
 * @param numFloors Number of floors in the building.
 */
void ElevatorControlSystem::initialize(int numElevators, int numFloors) {
  this->numFloors = numFloors;

  // Initialize boardedPassengers vector with zeros for each floor
  boardedPassengers.resize(numFloors + 1, 0);

  // Create elevators and connect their signals
  for (int i = 1; i <= numElevators; ++i) {
    Elevator *elevator = new Elevator(i, this, numFloors);
    elevators.push_back(elevator);

    // Connect elevator signals to ElevatorControlSystem slots
    connect(elevator, &Elevator::elevatorStatusChanged, this,
            &ElevatorControlSystem::handleElevatorStatusChanged);

    connect(elevator, &Elevator::arrivedAtFloor, this,
            [this](Elevator *elevator, int floor) {
              elevatorArrivedAtFloor(elevator, floor);
            });

    connect(elevator, &Elevator::connectToSafetyServices, this,
            &ElevatorControlSystem::handleHelpRequest);

    connect(elevator, &Elevator::helpResponseReceived, this,
            &ElevatorControlSystem::onHelpResponseReceived);

    DEBUG_LOG(QString("Elevator %1 created and signals connected.").arg(i));
  }

  DEBUG_LOG(QString("%1 elevators initialized for %2 floors.")
                .arg(numElevators)
                .arg(numFloors));
}

/**
 * @brief Starts the simulation by initializing parameters and starting the
 * simulation timer.
 * @param simulationTimeStep Simulation time step in milliseconds. Default is
 * 1000 ms.
 */
void ElevatorControlSystem::startSimulation(int simulationTimeStep) {
  this->simulationTimeStep = simulationTimeStep;
  simulationTime = 0;

  // Start the simulation timer
  simulationTimer->start(simulationTimeStep);
  DEBUG_LOG(QString("Simulation started with time step %1 ms.")
                .arg(simulationTimeStep));
}

/**
 * @brief Stops the simulation and emits the simulationStopped signal.
 */
void ElevatorControlSystem::stopSimulation() {
  // Stop the simulation timer
  simulationTimer->stop();

  // Emit signal to indicate simulation has stopped
  emit simulationStopped();
  DEBUG_LOG("Simulation stopped.");
}

/**
 * @brief Adds a passenger request to the simulation.
 * @param requestTime Time when the passenger request is made.
 * @param startFloor Passenger's starting floor.
 * @param destinationFloor Passenger's destination floor.
 * @param direction Direction of travel (ElevatorDirection::UP or
 * ElevatorDirection::DOWN).
 * @param openDoorActionSelected Whether the passenger wants to perform an open
 * door action.
 * @param closeDoorActionSelected Whether the passenger wants to perform a close
 * door action.
 * @param helpActionSelected Whether the passenger wants to request help.
 */
void ElevatorControlSystem::addPassengerRequest(int requestTime, int startFloor,
                                                int destinationFloor,
                                                int direction,
                                                bool openDoorActionSelected,
                                                bool closeDoorActionSelected,
                                                bool helpActionSelected) {
  // Create a new PassengerRequest and add it to the pending requests
  PassengerRequest request = {requestTime,
                              startFloor,
                              destinationFloor,
                              direction,
                              openDoorActionSelected,
                              closeDoorActionSelected,
                              helpActionSelected};
  pendingRequests.insert(request);

  // Log the addition of the passenger request
  DEBUG_LOG(
      QString("Passenger request added at time %1 from floor %2 to floor %3.")
          .arg(request.requestTime)
          .arg(request.startFloor)
          .arg(request.destinationFloor));
}

/**
 * @brief Adds a fire event to the simulation.
 * @param fireEventTime Time when the fire event occurs.
 * @param fireEventFloor Floor where the fire is detected.
 */
void ElevatorControlSystem::addFireEvent(int fireEventTime,
                                         int fireEventFloor) {
  // Create a new FireEvent and add it to the pending fire events
  FireEvent event = {fireEventTime, fireEventFloor};
  pendingFireEvents.insert(event);

  // Log the scheduling of the fire event
  DEBUG_LOG(QString("Fire event scheduled at time %1 on floor %2.")
                .arg(fireEventTime)
                .arg(fireEventFloor));
}

/**
 * @brief Adds a power outage event to the simulation.
 * @param powerOutageTime Time when the power outage occurs.
 */
void ElevatorControlSystem::addPowerOutageEvent(int powerOutageTime) {
  // Create a new PowerOutageEvent and add it to the pending power outage events
  PowerOutageEvent event = {powerOutageTime};
  pendingPowerOutageEvents.insert(event);

  // Log the scheduling of the power outage event
  DEBUG_LOG(QString("Power outage scheduled at simulation time %1.")
                .arg(powerOutageTime));
}

/**
 * @brief Gets the list of elevators in the system.
 * @return Constant reference to a vector of pointers to Elevator objects.
 */
const std::vector<Elevator *> &ElevatorControlSystem::getElevators() const {
  return elevators;
}

/**
 * @brief Updates the simulation time and processes events at each simulation
 * tick.
 *
 * This function increments the simulation time and processes any pending
 * passenger requests, fire events, and power outage events that are scheduled
 * for the current simulation time. It also checks whether the simulation should
 * stop based on pending requests and elevator states.
 */
void ElevatorControlSystem::updateSimulationTime() {
  // Update the simulation time
  simulationTime += simulationTimeStep / 1000;
  emit simulationTimeUpdated(simulationTime);
  DEBUG_LOG(
      QString("Simulation time updated to %1 seconds.").arg(simulationTime));

  // Process pending passenger requests
  auto requestItr = pendingRequests.begin();
  while (requestItr != pendingRequests.end() &&
         requestItr->requestTime <= simulationTime) {
    PassengerRequest request = *requestItr;
    requestItr = pendingRequests.erase(requestItr);

    waitingPassengers[request.startFloor].push_back(request);
    DEBUG_LOG(QString("Processing passenger request at time %1 from floor %2 "
                      "to floor %3.")
                  .arg(request.requestTime)
                  .arg(request.startFloor)
                  .arg(request.destinationFloor));

    assignElevatorToPickup(request);
  }

  // Process pending fire events
  auto fireItr = pendingFireEvents.begin();
  while (fireItr != pendingFireEvents.end() &&
         fireItr->eventTime <= simulationTime) {
    FireEvent event = *fireItr;
    fireItr = pendingFireEvents.erase(fireItr);

    DEBUG_LOG(QString("Triggering fire event at time %1 on floor %2.")
                  .arg(simulationTime)
                  .arg(event.floor));
    triggerFireEvent(event.floor);
  }

  // Process pending power outage events
  auto powerOutageItr = pendingPowerOutageEvents.begin();
  while (powerOutageItr != pendingPowerOutageEvents.end() &&
         powerOutageItr->eventTime <= simulationTime) {
    PowerOutageEvent event = *powerOutageItr;
    powerOutageItr = pendingPowerOutageEvents.erase(powerOutageItr);
    (void)event;

    DEBUG_LOG(
        QString("Triggering power outage at time %1.").arg(simulationTime));
    triggerPowerOutage();
  }

  // Check if all elevators are idle and doors are closed
  bool allElevatorsIdleAndDoorsClosed = true;
  for (Elevator *elevator : elevators) {
    if (elevator->getState() != ElevatorState::IDLE ||
        elevator->getDoorState() != DoorState::DOORS_CLOSED) {
      allElevatorsIdleAndDoorsClosed = false;
      break;
    }
  }

  if (pendingRequests.empty() && allElevatorsIdleAndDoorsClosed) {
    DEBUG_LOG("All elevators are idle with doors closed. Stopping simulation.");
    stopSimulation();
  }
}

/**
 * @brief Handles elevator status changes by emitting a signal to update the UI.
 * @param elevator Pointer to the elevator whose status has changed.
 */
void ElevatorControlSystem::handleElevatorStatusChanged(Elevator *elevator) {
  // Re-emit the signal to the UI
  emit elevatorStatusChanged(elevator);
  DEBUG_LOG(QString("Elevator %1 status changed.").arg(elevator->getId()));
}

/**
 * @brief Handles a help request from an elevator.
 * @param elevator Pointer to the elevator requesting help.
 */
void ElevatorControlSystem::handleHelpRequest(Elevator *elevator) {
  DEBUG_LOG(QString("Received help request from Elevator %1.")
                .arg(elevator->getId()));

  // Update safety services status to "Received"
  emit updateSafetyServicesStatus(elevator, "Received");

  // Send request to elevator
  helpActionPerformed = false;
  elevator->receiveHelpRequest();

  // Start timer to wait for the elevator's response (5 seconds)
  QTimer::singleShot(5000, this, [this, elevator]() {
    if (!helpActionPerformed) {
      // No response received within 5 seconds
      emit updateSafetyServicesStatus(elevator, "Calling 911");
      DEBUG_LOG(
          QString("No response from Elevator %1. Emergency services notified.")
              .arg(elevator->getId()));
    }
  });
}

/**
 * @brief Called when a help response is received from an elevator.
 * @param elevator Pointer to the elevator that responded.
 */
void ElevatorControlSystem::onHelpResponseReceived(Elevator *elevator) {
  DEBUG_LOG(QString("Received help response from Elevator %1.")
                .arg(elevator->getId()));

  // Update the flag
  helpActionPerformed = true;

  // Update safety services status to "Confirmed"
  emit updateSafetyServicesStatus(elevator, "Confirmed");
}

/**
 * @brief Assigns the best available elevator to pick up a passenger request.
 * @param request The passenger request to be serviced.
 *
 * This function evaluates all elevators to find the most suitable one to handle
 * the pickup request based on their current states and positions. It uses a
 * scoring system to determine the best elevator. If an appropriate elevator is
 * found, the request is assigned to it.
 */
void ElevatorControlSystem::assignElevatorToPickup(
    const PassengerRequest &request) {
  int bestScore = INT_MAX;
  Elevator *bestElevator = nullptr;

  // Evaluate each elevator to find the best candidate
  for (Elevator *elevator : elevators) {
    int elevatorScore = calculateElevatorScore(elevator, request);
    if (elevatorScore >= 0 && elevatorScore < bestScore) {
      bestScore = elevatorScore;
      bestElevator = elevator;
    }
  }

  if (bestElevator) {
    DEBUG_LOG(QString("Assigning Elevator %1 to pickup request at floor %2.")
                  .arg(bestElevator->getId())
                  .arg(request.startFloor));
    bestElevator->addPickupRequest(request.startFloor, request.direction);
  } else {
    DEBUG_LOG("No elevators available to handle the request at this time.");
  }
}

/**
 * @brief Handles an elevator arriving at a floor, managing passenger boarding
 * and departing.
 * @param elevator Pointer to the elevator that has arrived.
 * @param floor The floor number where the elevator has arrived.
 *
 * This function processes passengers exiting the elevator if it's their
 * destination floor, and boarding passengers who are waiting at this floor and
 * can be served by this elevator.
 */
void ElevatorControlSystem::elevatorArrivedAtFloor(Elevator *elevator,
                                                   int floor) {
  DEBUG_LOG(QString("Elevator %1 arrived at floor %2.")
                .arg(elevator->getId())
                .arg(floor));

  // Passengers exit the elevator if their destination floor is the current
  // floor
  if (boardedPassengers[floor] > 0) {
    DEBUG_LOG(QString("Passengers exiting Elevator %1 at floor %2.")
                  .arg(elevator->getId())
                  .arg(floor));

    boardedPassengers[floor] = 0;
    emit passengerExitedElevator(elevator);
  }

  // Check if there are passengers waiting to board at this floor
  if (waitingPassengers.count(floor) > 0) {
    std::vector<PassengerRequest> &passengers = waitingPassengers[floor];

    // Process each passenger waiting at this floor
    auto passengerItr = passengers.begin();
    while (passengerItr != passengers.end()) {
      PassengerRequest &passenger = *passengerItr;
      if (elevator->canPickupPassenger(passenger.startFloor,
                                       passenger.direction)) {
        DEBUG_LOG(QString("Passenger boarding Elevator %1 at floor %2, "
                          "selecting destination floor %3.")
                      .arg(elevator->getId())
                      .arg(floor)
                      .arg(passenger.destinationFloor));

        emit passengerBoardedElevator(elevator);

        // Set action flags in the elevator
        elevator->setOpenDoorActionPending(passenger.openDoorActionSelected);
        elevator->setCloseDoorActionPending(passenger.closeDoorActionSelected);
        elevator->setHelpActionPending(passenger.helpActionSelected);

        // Have the passenger select their destination floor
        elevator->passengerSelectedFloor(passenger.destinationFloor);

        schedulePassengerActions(passenger, elevator);

        // Increase the count of passengers headed to destination floor
        boardedPassengers[passenger.destinationFloor]++;

        // Remove the passenger from the waiting list
        passengerItr = passengers.erase(passengerItr);
      } else {
        ++passengerItr;
      }
    }

    // If no more passengers are waiting at this floor, remove the floor from
    // the waitingPassengers map
    if (passengers.empty()) {
      waitingPassengers.erase(floor);
    }
  }
}

/**
 * @brief Calculates a score representing how suitable an elevator is for
 * servicing a passenger request.
 * @param elevator Pointer to the elevator being evaluated.
 * @param request The passenger request to be serviced.
 * @return An integer score; lower scores indicate a better match. Returns -1 if
 * the elevator cannot serve the request.
 *
 * The scoring considers the elevator's current state, direction, and distance
 * from the passenger's floor. Elevators in the same direction and heading
 * toward the passenger's floor are given higher priority.
 */
int ElevatorControlSystem::calculateElevatorScore(
    Elevator *elevator, const PassengerRequest &request) {
  // Do not consider elevators in emergency state
  if (elevator->getState() == ElevatorState::EMERGENCY ||
      elevator->getState() == ElevatorState::EMERGENCY_MOVING) {
    return -1;
  }

  int distance = abs(elevator->getCurrentFloor() - request.startFloor);
  int priorityScore = 0;

  // Elevator is moving
  if (elevator->getState() == ElevatorState::MOVING ||
      elevator->getState() == ElevatorState::MOVING_TO_PICKUP) {
    // Direction matches request direction
    if (elevator->getDirection() == request.direction) {
      bool movingUp = (elevator->getDirection() == ElevatorDirection::UP);
      // Elevator has not yet passed the pickup floor
      if ((movingUp && elevator->getCurrentFloor() <= request.startFloor) ||
          (!movingUp && elevator->getCurrentFloor() >= request.startFloor)) {
        priorityScore = 1; // Highest priority
        DEBUG_LOG(QString("Elevator %1 is moving towards request floor %2 in "
                          "the same direction.")
                      .arg(elevator->getId())
                      .arg(request.startFloor));
      } else {
        priorityScore = 3; // Lower priority (passed the floor)
        DEBUG_LOG(
            QString("Elevator %1 has passed request floor %2. Lower priority.")
                .arg(elevator->getId())
                .arg(request.startFloor));
      }
    } else {
      priorityScore = 4; // Lower priority (opposite direction)
      DEBUG_LOG(QString("Elevator %1 is moving in opposite direction to "
                        "request. Lower priority.")
                    .arg(elevator->getId()));
    }
  }
  // Elevator is idle
  else if (elevator->getState() == ElevatorState::IDLE) {
    priorityScore = 2; // Medium priority
    DEBUG_LOG(
        QString("Elevator %1 is idle. Medium priority for request at floor %2.")
            .arg(elevator->getId())
            .arg(request.startFloor));
  }
  // Other states
  else {
    priorityScore = 5; // Lowest priority
    DEBUG_LOG(QString("Elevator %1 is in state %2. Assigning lowest priority.")
                  .arg(elevator->getId())
                  .arg(elevator->getState()));
  }

  // Increase priority score if elevator is moving towards a pickup
  if (elevator->getState() == ElevatorState::MOVING_TO_PICKUP) {
    priorityScore++;
  }

  // Compute total score
  int totalScore = (priorityScore * 1000) + distance;
  DEBUG_LOG(QString("Elevator %1 score for request at floor %2: %3")
                .arg(elevator->getId())
                .arg(request.startFloor)
                .arg(totalScore));

  return totalScore;
}

/**
 * @brief Schedules passenger-specific actions for the elevator to perform.
 * @param passenger The passenger request containing selected actions.
 * @param elevator Pointer to the elevator where actions are to be scheduled.
 *
 * This function sets pending action flags in the elevator based on the
 * passenger's selections, such as opening doors, closing doors, and requesting
 * help.
 */
void ElevatorControlSystem::schedulePassengerActions(
    const PassengerRequest &passenger, Elevator *elevator) {
  // Schedule Open Door Action
  if (passenger.openDoorActionSelected) {
    elevator->setOpenDoorActionPending(true);
    DEBUG_LOG(QString("Scheduled open door action for Elevator %1.")
                  .arg(elevator->getId()));
  }

  // Schedule Close Door Action
  if (passenger.closeDoorActionSelected) {
    elevator->setCloseDoorActionPending(true);
    DEBUG_LOG(QString("Scheduled close door action for Elevator %1.")
                  .arg(elevator->getId()));
  }

  // Schedule Help Request Action
  if (passenger.helpActionSelected) {
    elevator->setHelpActionPending(true);
    DEBUG_LOG(QString("Scheduled help request action for Elevator %1.")
                  .arg(elevator->getId()));
  }
}

/**
 * @brief Triggers a fire event, instructing all elevators to handle the
 * emergency.
 * @param fireFloor The floor where the fire is detected.
 *
 * All elevators will initiate emergency procedures, moving to safe floors and
 * allowing passengers to evacuate.
 */
void ElevatorControlSystem::triggerFireEvent(int fireFloor) {
  DEBUG_LOG(QString("Triggering fire event on floor %1.").arg(fireFloor));

  for (Elevator *elevator : elevators) {
    elevator->handleEmergency(fireFloor, true);
  }
}

/**
 * @brief Triggers a power outage event, instructing all elevators to handle the
 * emergency.
 *
 * All elevators will initiate emergency procedures for power outage, moving to
 * safe floors using backup power and allowing passengers to exit.
 */
void ElevatorControlSystem::triggerPowerOutage() {
  powerOutageActive = true;
  DEBUG_LOG("Triggering power outage event.");

  for (Elevator *elevator : elevators) {
    elevator->handleEmergency(-1, false);
  }
}
