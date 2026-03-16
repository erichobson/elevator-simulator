/**
 * @file Elevator.h
 * @brief Header file for the Elevator class.
 * @author Eric Hobson
 */

#ifndef ELEVATOR_H
#define ELEVATOR_H

// Qt headers
#include <QObject>
#include <QTimer>

// Standard library headers
#include <vector>

// Forward declarations
class ElevatorControlSystem;

/**
 * @struct ElevatorRequest
 * @brief Represents a request made to the elevator (either a pickup or a floor
 * selection).
 */
struct ElevatorRequest {
  int floor;     ///< The floor associated with the request
  int direction; ///< The direction of the request (UP or DOWN)
  bool isPickup; ///< Flag indicating if this is a pickup request
};

/**
 * @class Elevator
 * @brief Represents an elevator in the control system.
 */
class Elevator : public QObject {
  Q_OBJECT

public:
  // Constructor
  /**
   * @brief Constructs a new Elevator object.
   * @param id The unique identifier of the elevator.
   * @param controlSystem Pointer to the ElevatorControlSystem managing this
   * elevator.
   * @param numFloors The total number of floors the elevator can access.
   * @param parent Pointer to the parent QObject.
   */
  Elevator(int id, ElevatorControlSystem *controlSystem, int numFloors,
           QObject *parent = nullptr);

  // Getters
  /**
   * @brief Gets the ID of the elevator.
   * @return Elevator ID.
   */
  int getId() const;

  /**
   * @brief Gets the current floor of the elevator.
   * @return Current floor.
   */
  int getCurrentFloor() const;

  /**
   * @brief Gets the current state of the elevator.
   * @return Elevator state.
   */
  int getState() const;

  /**
   * @brief Gets the current door state of the elevator.
   * @return Door state.
   */
  int getDoorState() const;

  /**
   * @brief Gets the current direction of the elevator.
   * @return Elevator direction.
   */
  int getDirection() const;

  /**
   * @brief Gets the next destination floor of the elevator.
   * @return Next destination floor.
   */
  int getNextDestination() const;

  /**
   * @brief Checks if a help request is active.
   * @return True if help is requested; otherwise false.
   */
  bool getRequestHelpStatus() const;

  /**
   * @brief Checks if the overload sensor is triggered.
   * @return True if overload is triggered; otherwise false.
   */
  bool getOverloadTriggeredStatus() const;

  /**
   * @brief Checks if the light sensor is triggered.
   * @return True if light sensor is triggered; otherwise false.
   */
  bool getLightSensorTriggeredStatus() const;

  // Public Functions
  /**
   * @brief Adds a pickup request to the elevator's queue.
   * @param floor The floor where the pickup is requested.
   * @param direction The direction of the pickup request.
   */
  void addPickupRequest(int floor, int direction);

  /**
   * @brief Simulates pressing the open door button inside the elevator.
   */
  void openDoorButton();

  /**
   * @brief Simulates pressing the close door button inside the elevator.
   */
  void closeDoorButton();

  /**
   * @brief Toggles the light sensor state (simulating obstacle detection).
   */
  void setLightSensorTriggered();

  /**
   * @brief Toggles the overload sensor state (simulating elevator overload).
   */
  void setOverloadTriggered();

  /**
   * @brief Toggles the help request status.
   */
  void setRequestHelp();

  /**
   * @brief Handles emergency situations, such as fires or power outages.
   * @param eventFloor The floor where the emergency event occurred.
   * @param findSafeFloor Whether to find a safe floor (true for fire events).
   */
  void handleEmergency(int eventFloor, bool findSafeFloor = true);

  /**
   * @brief Processes a help request received from the control system.
   */
  void receiveHelpRequest();

  /**
   * @brief Processes a passenger's floor selection inside the elevator.
   * @param floor The floor selected by the passenger.
   */
  void passengerSelectedFloor(int floor);

  /**
   * @brief Checks if the given floor is a pickup floor in the elevator's queue.
   * @param floor The floor to check.
   * @return True if the floor is a pickup floor; otherwise false.
   */
  bool isPickupFloor(int floor) const;

  /**
   * @brief Determines if the elevator can pick up a passenger.
   * @param passengerFloor The floor where the passenger is waiting.
   * @param passengerDirection The direction the passenger wants to go.
   * @return True if the elevator can pick up the passenger; otherwise false.
   */
  bool canPickupPassenger(int passengerFloor, int passengerDirection) const;

  /**
   * @brief Sets whether an open door action is pending.
   * @param pending True if open door action is pending; otherwise false.
   */
  void setOpenDoorActionPending(bool pending);

  /**
   * @brief Sets whether a close door action is pending.
   * @param pending True if close door action is pending; otherwise false.
   */
  void setCloseDoorActionPending(bool pending);

  /**
   * @brief Sets whether a help action is pending.
   * @param pending True if help action is pending; otherwise false.
   */
  void setHelpActionPending(bool pending);

signals:
  /**
   * @brief Signal emitted when the elevator status changes.
   * @param elevator Pointer to the elevator.
   */
  void elevatorStatusChanged(Elevator *elevator);

  /**
   * @brief Signal emitted when the elevator door status changes.
   * @param elevator Pointer to the elevator.
   */
  void elevatorDoorStatusChanged(Elevator *elevator);

  /**
   * @brief Signal emitted when the elevator arrives at a floor.
   * @param elevator Pointer to the elevator.
   * @param floor The floor number.
   */
  void arrivedAtFloor(Elevator *elevator, int floor);

  /**
   * @brief Signal emitted when a passenger selects a floor.
   * @param elevator Pointer to the elevator.
   * @param floor The floor selected.
   */
  void passengerSelectedFloorSignal(Elevator *elevator, int floor);

  /**
   * @brief Signal emitted when the light sensor state changes.
   * @param elevator Pointer to the elevator.
   */
  void lightSensorSignal(Elevator *elevator);

  /**
   * @brief Signal emitted when the overload sensor state changes.
   * @param elevator Pointer to the elevator.
   */
  void overloadSensorSignal(Elevator *elevator);

  /**
   * @brief Signal emitted when a help request is made.
   * @param elevator Pointer to the elevator.
   */
  void requestHelpSignal(Elevator *elevator);

  /**
   * @brief Signal emitted when the open door button is pressed.
   * @param elevator Pointer to the elevator.
   */
  void openButtonPressed(Elevator *elevator);

  /**
   * @brief Signal emitted when the close door button is pressed.
   * @param elevator Pointer to the elevator.
   */
  void closeButtonPressed(Elevator *elevator);

  /**
   * @brief Signal emitted when the help button is pressed.
   * @param elevator Pointer to the elevator.
   */
  void helpButtonPressed(Elevator *elevator);

  /**
   * @brief Signal emitted to connect to safety services.
   * @param elevator Pointer to the elevator.
   */
  void connectToSafetyServices(Elevator *elevator);

  /**
   * @brief Signal emitted when a fire event is received.
   * @param elevator Pointer to the elevator.
   */
  void fireEventReceived(Elevator *elevator);

  /**
   * @brief Signal emitted when a power outage event is received.
   * @param elevator Pointer to the elevator.
   */
  void powerOutageEventReceived(Elevator *elevator);

  /**
   * @brief Signal emitted when a help response is received.
   * @param elevator Pointer to the elevator.
   */
  void helpResponseReceived(Elevator *elevator);

  /**
   * @brief Signal emitted when the help request status updates.
   * @param elevator Pointer to the elevator.
   * @param requested True if help is requested; otherwise false.
   */
  void helpRequestStatusUpdate(Elevator *elevator, bool requested);

  /**
   * @brief Signal emitted when a warning is to be displayed.
   * @param elevator Pointer to the elevator.
   * @param event Integer representation of warning to be displayed.
   */
  void displayWarning(Elevator *elevator, int event);

private slots:
  // Private Slots
  /**
   * @brief Slot called when the doors have fully opened.
   */
  void doorsOpened();

  /**
   * @brief Slot called when the doors have fully closed.
   */
  void doorsClosed();

  /**
   * @brief Slot called to initiate closing the doors.
   */
  void startClosingDoors();

private:
  // Private Attributes
  int id;                 ///< Elevator ID
  int currentFloor;       ///< Current floor
  int state;              ///< Elevator state
  int doorState;          ///< Door state
  int direction;          ///< Elevator direction
  int numFloors;          ///< Number of floors in the building
  bool requestHelp;       ///< Flag indicating if help is requested
  bool overloadTriggered; ///< Flag indicating if overload sensor is triggered
  bool lightSensorTriggered; ///< Flag indicating if light sensor is triggered
  int lightSensorTriggeredCount; ///< Count of consecutive light sensor triggers
  ElevatorControlSystem *controlSystem; ///< Pointer to the control system
  std::vector<ElevatorRequest> pendingRequests; ///< Queue of pending requests
  std::vector<bool> floorButtons; ///< Floor buttons pressed inside the elevator
  QTimer *doorOpenTimer;          ///< Timer for keeping doors open
  QTimer *doorOpeningTimer;       ///< Timer for door opening animation
  QTimer *doorClosingTimer;       ///< Timer for door closing animation
  bool
      openDoorActionPending; ///< Flag indicating if open door action is pending
  bool closeDoorActionPending; ///< Flag indicating if close door action is
                               ///< pending
  bool helpActionPending;      ///< Flag indicating if help action is pending

  // Private Functions
  /**
   * @brief Updates the elevator's state based on current conditions.
   */
  void updateState();

  /**
   * @brief Moves the elevator one floor in the current direction.
   */
  void move();

  /**
   * @brief Handles actions upon arriving at a floor.
   * @param floor The floor number the elevator has arrived at.
   */
  void arriveAtFloor(int floor);

  /**
   * @brief Checks if there are any stops above the current floor.
   * @return True if there are stops above; otherwise false.
   */
  bool hasStopsAbove() const;

  /**
   * @brief Checks if there are any stops below the current floor.
   * @return True if there are stops below; otherwise false.
   */
  bool hasStopsBelow() const;

  /**
   * @brief Checks if there are any pending stops.
   * @return True if there are pending stops; otherwise false.
   */
  bool hasPendingStops() const;

  /**
   * @brief Finds the closest safe floor during an emergency.
   * @param floor The floor to avoid (e.g., the floor with a fire).
   * @return The closest safe floor number.
   */
  int findClosestSafeFloor(int floor) const;

  /**
   * @brief Moves the elevator to a specific target floor.
   * @param floor The target floor number.
   */
  void moveToTargetFloor(int floor);
};

#endif // ELEVATOR_H
