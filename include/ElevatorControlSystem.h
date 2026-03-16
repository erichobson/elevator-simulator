/**
 * @file ElevatorControlSystem.h
 * @brief Header file for the ElevatorControlSystem class.
 * @author Eric Hobson
 */

#ifndef ELEVATORCONTROLSYSTEM_H
#define ELEVATORCONTROLSYSTEM_H

// Qt headers
#include <QObject>
#include <QTimer>

// Standard library headers
#include <map>
#include <set>
#include <vector>

// Project headers
#include "Elevator.h"

/**
 * @struct FireEvent
 * @brief Represents a fire event in the elevator system.
 */
struct FireEvent {
  int eventTime; ///< Time at which the fire event occurs
  int floor;     ///< Floor where the fire event is detected
};

/**
 * @struct PowerOutageEvent
 * @brief Represents a power outage event in the elevator system.
 */
struct PowerOutageEvent {
  int eventTime; ///< Time at which the power outage occurs
};

/**
 * @struct PassengerRequest
 * @brief Represents a passenger's elevator request.
 */
struct PassengerRequest {
  int requestTime;      ///< Time at which the passenger makes the request
  int startFloor;       ///< Floor where the passenger starts
  int destinationFloor; ///< Floor where the passenger wants to go
  int direction;        ///< Direction of travel (UP or DOWN)

  // Passenger action selections
  bool openDoorActionSelected;  ///< Whether the passenger wants to open doors
  bool closeDoorActionSelected; ///< Whether the passenger wants to close doors
  bool helpActionSelected;      ///< Whether the passenger requests help

  // Action performed flags
  bool openDoorActionPerformed = false; ///< Flag for open door action performed
  bool closeDoorActionPerformed =
      false;                        ///< Flag for close door action performed
  bool helpActionPerformed = false; ///< Flag for help action performed
};

/**
 * @struct PassengerRequestComparator
 * @brief Comparator for sorting PassengerRequests by requestTime.
 */
struct PassengerRequestComparator {
  /**
   * @brief Comparison operator to sort PassengerRequests.
   * @param lhs Left-hand side PassengerRequest
   * @param rhs Right-hand side PassengerRequest
   * @return True if lhs.requestTime < rhs.requestTime
   */
  bool operator()(const PassengerRequest &lhs,
                  const PassengerRequest &rhs) const {
    return lhs.requestTime < rhs.requestTime;
  }
};

/**
 * @struct FireEventComparator
 * @brief Comparator for sorting FireEvents by eventTime.
 */
struct FireEventComparator {
  /**
   * @brief Comparison operator to sort FireEvents.
   * @param lhs Left-hand side FireEvent
   * @param rhs Right-hand side FireEvent
   * @return True if lhs.eventTime < rhs.eventTime
   */
  bool operator()(const FireEvent &lhs, const FireEvent &rhs) const {
    return lhs.eventTime < rhs.eventTime;
  }
};

/**
 * @struct PowerOutageEventComparator
 * @brief Comparator for sorting PowerOutageEvents by eventTime.
 */
struct PowerOutageEventComparator {
  /**
   * @brief Comparison operator to sort PowerOutageEvents.
   * @param lhs Left-hand side PowerOutageEvent
   * @param rhs Right-hand side PowerOutageEvent
   * @return True if lhs.eventTime < rhs.eventTime
   */
  bool operator()(const PowerOutageEvent &lhs,
                  const PowerOutageEvent &rhs) const {
    return lhs.eventTime < rhs.eventTime;
  }
};

/**
 * @class ElevatorControlSystem
 * @brief Controls the overall operation of the elevator system.
 *
 * The ElevatorControlSystem manages elevator operations, processes passenger
 * requests, handles events such as fires and power outages, and coordinates
 * communication between elevators and the user interface.
 */
class ElevatorControlSystem : public QObject {
  Q_OBJECT

public:
  /**
   * @brief Gets the singleton instance of the ElevatorControlSystem.
   * @return Reference to the ElevatorControlSystem instance.
   */
  static ElevatorControlSystem &getInstance();

  // Initialization
  /**
   * @brief Initializes the elevator control system with elevators and floors.
   * @param numElevators Number of elevators in the system.
   * @param numFloors Number of floors in the building.
   */
  void initialize(int numElevators, int numFloors);

  // Simulation control
  /**
   * @brief Starts the simulation.
   * @param simulationTimeStep Simulation time step in milliseconds (default is
   * 1000 ms).
   */
  void startSimulation(int simulationTimeStep = 1000);

  /**
   * @brief Stops the simulation.
   */
  void stopSimulation();

  // Handle passenger requests and events
  /**
   * @brief Adds a passenger request to the system.
   * @param requestTime Time when the request is made.
   * @param startFloor Passenger's starting floor.
   * @param destinationFloor Passenger's destination floor.
   * @param direction Direction of travel (UP or DOWN).
   * @param openDoorActionSelected If the passenger wants to open doors.
   * @param closeDoorActionSelected If the passenger wants to close doors.
   * @param helpActionSelected If the passenger requests help.
   */
  void addPassengerRequest(int requestTime, int startFloor,
                           int destinationFloor, int direction,
                           bool openDoorActionSelected,
                           bool closeDoorActionSelected,
                           bool helpActionSelected);

  /**
   * @brief Adds a fire event to the system.
   * @param fireEventTime Time when the fire event occurs.
   * @param fireEventFloor Floor where the fire is detected.
   */
  void addFireEvent(int fireEventTime, int fireEventFloor);

  /**
   * @brief Adds a power outage event to the system.
   * @param powerOutageTime Time when the power outage occurs.
   */
  void addPowerOutageEvent(int powerOutageTime);

  // Access elevators
  /**
   * @brief Gets the list of elevators in the system.
   * @return Constant reference to the vector of Elevator pointers.
   */
  const std::vector<Elevator *> &getElevators() const;

signals:
  /**
   * @brief Signal emitted to update the safety services status.
   * @param elevator Pointer to the elevator.
   * @param status The new status text.
   */
  void updateSafetyServicesStatus(Elevator *elevator, const QString &status);

  /**
   * @brief Signal emitted when a passenger boards an elevator.
   * @param elevator Pointer to the elevator.
   */
  void passengerBoardedElevator(Elevator *elevator);

  /**
   * @brief Signal emitted when a passenger exits an elevator.
   * @param elevator Pointer to the elevator.
   */
  void passengerExitedElevator(Elevator *elevator);

  /**
   * @brief Signal emitted to update the simulation time.
   * @param currentTime The current simulation time in seconds.
   */
  void simulationTimeUpdated(int currentTime);

  /**
   * @brief Signal emitted when an elevator's status changes.
   * @param elevator Pointer to the elevator with updated status.
   */
  void elevatorStatusChanged(Elevator *elevator);

  /**
   * @brief Signal emitted when the simulation stops.
   */
  void simulationStopped();

private slots:
  /**
   * @brief Slot called to update the simulation at each time step.
   */
  void updateSimulationTime();

  /**
   * @brief Slot called when an elevator's status changes.
   * @param elevator Pointer to the elevator with updated status.
   */
  void handleElevatorStatusChanged(Elevator *elevator);

  /**
   * @brief Slot called when a help request is received from an elevator.
   * @param elevator Pointer to the elevator requesting help.
   */
  void handleHelpRequest(Elevator *elevator);

  /**
   * @brief Slot called when a help response is received.
   * @param elevator Pointer to the elevator that received the help response.
   */
  void onHelpResponseReceived(Elevator *elevator);

private:
  // Private constructor for Singleton pattern
  /**
   * @brief Constructs the ElevatorControlSystem object.
   * @param parent Pointer to the parent QObject.
   */
  explicit ElevatorControlSystem(QObject *parent = nullptr);

  // Delete copy constructor and assignment operator
  ElevatorControlSystem(const ElevatorControlSystem &) = delete;
  ElevatorControlSystem &operator=(const ElevatorControlSystem &) = delete;

  // Simulation components
  QTimer *simulationTimer; ///< Timer for the simulation loop
  int simulationTime;      ///< Current simulation time in seconds
  int simulationTimeStep;  ///< Simulation time step in milliseconds

  // Elevators and floors
  std::vector<Elevator *> elevators; ///< List of elevators in the system
  int numFloors;                     ///< Number of floors in the building

  // Event queues
  std::multiset<FireEvent, FireEventComparator>
      pendingFireEvents; ///< Pending fire events
  std::multiset<PowerOutageEvent, PowerOutageEventComparator>
      pendingPowerOutageEvents; ///< Pending power outage events
  std::multiset<PassengerRequest, PassengerRequestComparator>
      pendingRequests; ///< Pending passenger requests

  // Passenger management
  std::map<int, std::vector<PassengerRequest>>
      waitingPassengers;              ///< Passengers waiting on each floor
  std::vector<int> boardedPassengers; ///< Count of boarded passengers per floor

  // Helper methods
  void assignElevatorToPickup(const PassengerRequest &request);
  void elevatorArrivedAtFloor(Elevator *elevator, int floor);

  int calculateElevatorScore(Elevator *elevator,
                             const PassengerRequest &request);
  void schedulePassengerActions(const PassengerRequest &passenger,
                                Elevator *elevator);

  void triggerFireEvent(int fireFloor);
  void triggerPowerOutage();

  // Flags and response tracking
  bool powerOutageActive; ///< Flag indicating if a power outage is ongoing
  bool passengerResponse; ///< Flag indicating if a passenger response was
                          ///< received

  bool openDoorActionPerformed;  ///< Flag for open door action performed
  bool closeDoorActionPerformed; ///< Flag for close door action performed
  bool helpActionPerformed;      ///< Flag for help action performed
};

#endif // ELEVATORCONTROLSYSTEM_H
