/**
 * @file MainWindow.h
 * @brief Header file for the MainWindow class.
 * @author Eric Hobson
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// Qt headers
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QListWidget>
#include <QMainWindow>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

// Project headers
#include "Elevator.h"
#include "ElevatorControlSystem.h"

/**
 * @struct ElevatorControls
 * @brief Contains control buttons for an elevator in the UI.
 */
struct ElevatorControls {
  QPushButton
      *elevatorOverloadTriggeredButton; ///< Button to trigger overload sensor
  QPushButton
      *elevatorLightSensorTriggeredButton; ///< Button to trigger light sensor
  QPushButton *elevatorHelpButton;         ///< Button to simulate help request
};

/**
 * @struct PassengerInput
 * @brief Contains input controls for simulating a passenger in the UI.
 */
struct PassengerInput {
  // Passenger activation and timing controls
  QCheckBox *enableCheckBox; ///< Checkbox to enable/disable the passenger
  QSpinBox *timeSpinBox;     ///< Spin box to set the request time

  // Passenger floor selection controls
  QComboBox *startFloorComboBox;      ///< Combo box to select starting floor
  QRadioButton *upRadioButton;        ///< Radio button to select up direction
  QRadioButton *downRadioButton;      ///< Radio button to select down direction
  QButtonGroup *directionButtonGroup; ///< Button group for direction selection
  QComboBox *destFloorComboBox;       ///< Combo box to select destination floor

  // Passenger action checkboxes
  QCheckBox *openDoorActionCheckBox;  ///< Checkbox to select open door action
  QCheckBox *closeDoorActionCheckBox; ///< Checkbox to select close door action
  QCheckBox *helpActionCheckBox;      ///< Checkbox to select help action

  // Flags to indicate selected actions
  bool openDoorActionSelected;  ///< Flag for open door action
  bool closeDoorActionSelected; ///< Flag for close door action
  bool helpActionSelected;      ///< Flag for help action
};

/**
 * @class MainWindow
 * @brief Main window class for the Elevator System Simulator application.
 */
class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  /**
   * @brief Constructs the MainWindow object.
   * @param parent Pointer to the parent widget.
   */
  explicit MainWindow(QWidget *parent = nullptr);

public slots:
  /**
   * @brief Starts the simulation.
   */
  void startSimulation();

  /**
   * @brief Reset the simulation.
   */
  void resetSimulation();

  /**
   * @brief Updates the simulation time and UI elements.
   * @param currentTime The current simulation time in seconds.
   */
  void updateSimulation(int currentTime);

private slots:
  // Simulation control slots
  /**
   * @brief Slot called when the simulation stops.
   */
  void onSimulationStopped();

  // Elevator status update slots
  /**
   * @brief Slot called when the status of an elevator changes.
   * @param elevator Pointer to the elevator with the updated status.
   */
  void onElevatorStatusChanged(Elevator *elevator);

  // Passenger input change handlers
  /**
   * @brief Slot called when the starting floor selection changes.
   * @param passengerIndex Index of the passenger.
   */
  void startingFloorChanged(int passengerIndex);

  /**
   * @brief Slot called when the direction selection changes.
   * @param passengerIndex Index of the passenger.
   */
  void directionChanged(int passengerIndex);

  // Elevator event handlers
  /**
   * @brief Slot called when a passenger boards an elevator.
   * @param elevator Pointer to the elevator.
   */
  void onPassengerBoardedElevator(Elevator *elevator);

  /**
   * @brief Slot called when a passenger exits an elevator.
   * @param elevator Pointer to the elevator.
   */
  void onPassengerExitedElevator(Elevator *elevator);

  /**
   * @brief Slot called when a passenger selects a floor.
   * @param elevator Pointer to the elevator.
   * @param floor The floor selected by the passenger.
   */
  void onPassengerSelectedFloor(Elevator *elevator, int floor);

  /**
   * @brief Slot called when a help request update is received.
   * @param elevator Pointer to the elevator.
   */
  void onRequestHelpUpdate(Elevator *elevator);

  /**
   * @brief Slot called when the help request status updates.
   * @param elevator Pointer to the elevator.
   * @param request True if help is requested, false otherwise.
   */
  void onRequestHelpStatusUpdate(Elevator *elevator, bool request);

  /**
   * @brief Slot called when the light sensor is triggered.
   * @param elevator Pointer to the elevator.
   */
  void onLightSensorTriggered(Elevator *elevator);

  /**
   * @brief Slot called when the overload sensor is triggered.
   * @param elevator Pointer to the elevator.
   */
  void onOverloadSensorTriggered(Elevator *elevator);

  /**
   * @brief Slot called when the open button is pressed.
   * @param elevator Pointer to the elevator.
   */
  void onOpenButtonPressed(Elevator *elevator);

  /**
   * @brief Slot called when the close button is pressed.
   * @param elevator Pointer to the elevator.
   */
  void onCloseButtonPressed(Elevator *elevator);

  /**
   * @brief Slot called when the help button is pressed.
   * @param elevator Pointer to the elevator.
   */
  void onHelpButtonPressed(Elevator *elevator);

  /**
   * @brief Slot called when a fire event is received.
   * @param elevator Pointer to the elevator.
   */
  void onFireEventReceived(Elevator *elevator);

  /**
   * @brief Slot called when a power outage event is received.
   * @param elevator Pointer to the elevator.
   */
  void onPowerOutageEventReceived(Elevator *elevator);

  /**
   * @brief Updates the safety services status label.
   * @param elevator Pointer to the elevator.
   * @param status The new status text.
   */
  void updateSafetyServicesStatus(Elevator *elevator, const QString &status);

  /**
   * @brief Simulates a warning on the elevator
   * @param elevator Pointer to the elevator.
   * @param event Event to be displayed.
   */
  void onElevatorWarning(Elevator *elevator, int eventType);

private:
  // UI setup methods
  /**
   * @brief Sets up the user interface elements.
   */
  void setupInterface();

  /**
   * @brief Sets up the elevator status displays.
   * @param elevatorStatusLayout Pointer to the layout for elevator statuses.
   */
  void setupElevators(QHBoxLayout *elevatorStatusLayout);

  /**
   * @brief Sets up the passenger controls in the UI.
   * @param layout Pointer to the layout for passenger controls.
   */
  void setupPassengerControls(QHBoxLayout *layout);

  /**
   * @brief Connects signals and slots for UI elements and simulation.
   */
  void setupSignals() const;

  // UI update methods
  /**
   * @brief Updates the elevator direction symbol in the UI.
   * @param directionLabel Pointer to the QLabel displaying the direction.
   * @param direction The current direction of the elevator.
   */
  void updateElevatorDirection(QLabel *directionLabel, int direction);

  /**
   * @brief Updates the elevator door status text in the UI.
   * @param doorStatusLabel Pointer to the QLabel displaying the door status.
   * @param doorState The current door state of the elevator.
   */
  void updateElevatorDoorState(QLabel *doorStatusLabel, int doorState);

  /**
   * @brief Updates the UI elements for a specific elevator.
   * @param id The index of the elevator.
   * @param elevator Pointer to the elevator object.
   */
  void updateElevatorUI(int id, Elevator *elevator);

  // Logging methods
  /**
   * @brief Logs an event for a specific elevator.
   * @param id The index of the elevator.
   * @param eventMessage The message to log.
   */
  void logElevatorEvent(int id, const QString &eventMessage);

  /**
   * @brief Detects and returns a description of events that occurred for the
   * elevator.
   * @param id The index of the elevator.
   * @param elevator Pointer to the elevator object.
   * @return A string describing the event.
   */
  QString detectElevatorEvent(int id, Elevator *elevator);

  // Simulation parameters
  int maxPassengers;  ///< Maximum number of passengers
  int numFloors;      ///< Number of floors in the simulation
  int simulationTime; ///< Current simulation time in seconds

  // Elevator control system
  ElevatorControlSystem
      &elevatorControlSystem; ///< Reference to the control system

  // UI components
  QWidget *centralWidget;   ///< Central widget of the main window
  QLabel *timeLabel;        ///< Label to display simulation time
  QPushButton *startButton; ///< Button to start the simulation
  QPushButton *resetButton; ///< Button to reset the simulation

  // Elevator status tracking
  QVector<int> elevatorPreviousStates; ///< Stores previous states of elevators
  QVector<int>
      elevatorPreviousDoorStates; ///< Stores previous door states of elevators

  // Event controls
  QCheckBox *fireEventCheckBox;      ///< Checkbox to enable fire event
  QSpinBox *fireEventTimeSpinBox;    ///< Spin box to set fire event time
  QComboBox *fireEventFloorComboBox; ///< Combo box to set fire event floor
  QCheckBox *powerOutageCheckBox;    ///< Checkbox to enable power outage event
  QSpinBox *powerOutageTimeSpinBox;  ///< Spin box to set power outage time

  // Safety services status
  QLabel
      *safetyServicesStatusLabel; ///< Label to display safety services status

  // Elevator UI elements
  QList<QLabel *> elevatorFloorLabels; ///< Labels to display elevator floors
  QList<QLabel *>
      elevatorDirectionSymbols; ///< Labels to display elevator directions
  QList<QLabel *> elevatorDoorStatusLabels; ///< Labels to display door statuses
  QList<QListWidget *> elevatorLogWidgets; ///< Widgets to display elevator logs

  // Passenger inputs and controls
  QList<PassengerInput> passengerInputs; ///< List of passenger input controls
  QList<ElevatorControls>
      elevatorControlButtons; ///< List of elevator control buttons
};

#endif // MAINWINDOW_H
