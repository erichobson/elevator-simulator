/**
 * @file MainWindow.cpp
 * @brief Implementation file for the MainWindow class.
 * @author Eric Hobson
 */

#include "MainWindow.h"

// Qt headers
#include <QApplication>
#include <QBoxLayout>
#include <QButtonGroup>
#include <QDebug>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QObject>
#include <QProcess>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>

// Project headers
#include "Enums.h"

// Constants
const int NUM_FLOORS = 5;     ///< Number of floors in the simulation
const int NUM_ELEVATORS = 2;  ///< Number of elevators in the simulation
const int MAX_PASSENGERS = 4; ///< Maximum number of passengers

// Static variables
static bool simulationRunning =
    false; ///< Flag indicating if the simulation is running

/**
 * @brief Constructs the MainWindow object.
 * @param parent Pointer to the parent widget.
 */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), maxPassengers(MAX_PASSENGERS), numFloors(NUM_FLOORS),
      simulationTime(0),
      elevatorControlSystem(ElevatorControlSystem::getInstance()),
      elevatorPreviousStates(NUM_ELEVATORS, ElevatorState::IDLE),
      elevatorPreviousDoorStates(NUM_ELEVATORS, DoorState::DOORS_CLOSED) {
  // Initialize the Elevator Control System
  elevatorControlSystem.initialize(NUM_ELEVATORS, numFloors);

  // Setup the user interface
  setupInterface();

  // Connect signals and slots
  setupSignals();
}

/**
 * @brief Starts the simulation by initializing parameters and processing
 * passenger inputs.
 */
void MainWindow::startSimulation() {
  const int simulationTimeStep = 1000; // Simulation time step in milliseconds
  bool atLeastOnePassengerEnabled = false;

  // Disable the start button to prevent multiple clicks
  startButton->setEnabled(false);

  // Reset simulation time and update the time label
  simulationTime = 0;
  timeLabel->setText("Simulation Time: 0");

  // Clear elevator log widgets
  for (auto logWidget : elevatorLogWidgets) {
    logWidget->clear();
  }

  // Process passenger inputs
  for (int i = 0; i < maxPassengers; ++i) {
    PassengerInput &input = passengerInputs[i];

    if (input.enableCheckBox->isChecked()) {
      atLeastOnePassengerEnabled = true;

      // Retrieve passenger input values
      int requestTime = input.timeSpinBox->value();
      int startFloor = input.startFloorComboBox->currentText().toInt();
      int destinationFloorIndex = input.destFloorComboBox->currentIndex();

      // Validate destination floor selection
      if (destinationFloorIndex <= 0) {
        QMessageBox::warning(
            this, "No Destination Floor",
            QString("Please select a destination floor for Passenger %1.")
                .arg(i + 1));
        startButton->setEnabled(true);
        return;
      }

      int destinationFloor = input.destFloorComboBox->currentText().toInt();

      // Determine the direction based on radio button selection
      int direction = input.upRadioButton->isChecked()
                          ? ElevatorDirection::UP
                          : ElevatorDirection::DOWN;

      // Get passenger action selections
      input.openDoorActionSelected = input.openDoorActionCheckBox->isChecked();
      input.closeDoorActionSelected =
          input.closeDoorActionCheckBox->isChecked();
      input.helpActionSelected = input.helpActionCheckBox->isChecked();

      // Add passenger request to the Elevator Control System
      elevatorControlSystem.addPassengerRequest(
          requestTime, startFloor, destinationFloor, direction,
          input.openDoorActionSelected, input.closeDoorActionSelected,
          input.helpActionSelected);

      // Add fire event if enabled
      if (fireEventCheckBox->isChecked()) {
        elevatorControlSystem.addFireEvent(
            fireEventTimeSpinBox->value(),
            fireEventFloorComboBox->currentText().toInt());
      }

      // Add power outage event if enabled
      if (powerOutageCheckBox->isChecked()) {
        elevatorControlSystem.addPowerOutageEvent(
            powerOutageTimeSpinBox->value());
      }
    }
  }

  // Check if at least one passenger is enabled
  if (!atLeastOnePassengerEnabled) {
    QMessageBox::warning(
        this, "No Passengers",
        "Please enable at least one passenger before starting the simulation.");
    startButton->setEnabled(true);
    return;
  }

  // Start the simulation
  elevatorControlSystem.startSimulation(simulationTimeStep);
  simulationRunning = true;
}

/**
 * @brief Resets the simulation by restarting the application.
 */
void MainWindow::resetSimulation() {
  // Get the application file path and arguments
  QString program = QCoreApplication::applicationFilePath();
  QStringList arguments = QCoreApplication::arguments();
  arguments.removeAll("--restart"); // Remove any existing restart flags

  // Start a detached process to restart the application
  QProcess::startDetached(program, arguments);

  // Quit the current application instance
  QCoreApplication::quit();
}

/**
 * @brief Updates the simulation time display in the UI.
 * @param currentTime The current simulation time in seconds.
 */
void MainWindow::updateSimulation(int currentTime) {
  simulationTime = currentTime;

  // Update the time label with the new simulation time
  timeLabel->setText(QString("Simulation Time: %1").arg(simulationTime));
}

/**
 * @brief Slot called when the simulation stops, enabling the start button.
 */
void MainWindow::onSimulationStopped() {
  simulationRunning = false;

  // Enable the start button to allow restarting the simulation
  startButton->setEnabled(true);
}

/**
 * @brief Slot called when the status of an elevator changes.
 * @param elevator Pointer to the elevator with the updated status.
 */
void MainWindow::onElevatorStatusChanged(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  // Verify that the elevator ID is within the valid range
  if (id >= 0 && id < elevatorFloorLabels.size()) {
    // Update the UI elements for the elevator
    updateElevatorUI(id, elevator);

    // Detect any events that occurred and get an event message
    QString eventMessage = detectElevatorEvent(id, elevator);

    // If there's an event message, log it
    if (!eventMessage.isEmpty()) {
      logElevatorEvent(id, eventMessage);
    }

    // Update previous state records for future comparisons
    elevatorPreviousStates[id] = elevator->getState();
    elevatorPreviousDoorStates[id] = elevator->getDoorState();
  }
}

/**
 * @brief Slot called when the starting floor selection changes for a passenger.
 * @param passengerIndex Index of the passenger (zero-based).
 */
void MainWindow::startingFloorChanged(int passengerIndex) {
  PassengerInput &input = passengerInputs[passengerIndex];

  // Get the selected starting floor
  int startingFloor = input.startFloorComboBox->currentText().toInt();

  // Enable or disable the up/down direction radio buttons based on starting
  // floor
  input.upRadioButton->setEnabled(startingFloor !=
                                  numFloors); // Disable 'Up' if on top floor
  input.downRadioButton->setEnabled(startingFloor !=
                                    1); // Disable 'Down' if on ground floor

  // Update the destination floor options based on the new direction
  directionChanged(passengerIndex);
}

/**
 * @brief Slot called when the direction selection changes for a passenger.
 * @param passengerIndex Index of the passenger (zero-based).
 */
void MainWindow::directionChanged(int passengerIndex) {
  PassengerInput &input = passengerInputs[passengerIndex];

  // Get the starting floor
  int startingFloor = input.startFloorComboBox->currentText().toInt();

  // Determine the selected direction
  int direction = input.upRadioButton->isChecked() ? ElevatorDirection::UP
                                                   : ElevatorDirection::DOWN;

  // Clear and reset the destination floor combo box
  input.destFloorComboBox->clear();
  input.destFloorComboBox->addItem("Select Floor");

  // Populate destination floor options based on direction
  if (direction == ElevatorDirection::UP) {
    // For 'Up' direction, add floors above the starting floor
    for (int floor = startingFloor + 1; floor <= numFloors; ++floor) {
      input.destFloorComboBox->addItem(QString::number(floor));
    }
  } else if (direction == ElevatorDirection::DOWN) {
    // For 'Down' direction, add floors below the starting floor
    for (int floor = startingFloor - 1; floor >= 1; --floor) {
      input.destFloorComboBox->addItem(QString::number(floor));
    }
  }

  // Reset the selection to the first item
  input.destFloorComboBox->setCurrentIndex(0);
}

/**
 * @brief Slot called when a passenger boards an elevator.
 * @param elevator Pointer to the elevator.
 */
void MainWindow::onPassengerBoardedElevator(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index
  QString eventMessage = "Passenger boarded the elevator.";

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when a passenger exits an elevator.
 * @param elevator Pointer to the elevator.
 */
void MainWindow::onPassengerExitedElevator(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index
  QString eventMessage = "Passenger exited the elevator.";

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when a passenger selects a floor inside an elevator.
 * @param elevator Pointer to the elevator.
 * @param floor The floor selected by the passenger.
 */
void MainWindow::onPassengerSelectedFloor(Elevator *elevator, int floor) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index
  QString eventMessage = QString("Passenger selected floor %1.").arg(floor);

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when a passenger requests help.
 * @param elevator Pointer to the elevator where the help was requested.
 */
void MainWindow::onRequestHelpUpdate(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  // Determine the help request status
  QString status = elevator->getRequestHelpStatus() ? "requested" : "cancelled";

  // Construct the event message
  QString eventMessage = QString("Passenger has %1 help.").arg(status);

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when the elevator responds to Safety Services' request.
 * @param elevator Pointer to the elevator.
 * @param requestHelp True if help is confirmed, false otherwise.
 */
void MainWindow::onRequestHelpStatusUpdate(Elevator *elevator,
                                           bool requestHelp) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  // Determine the response status
  QString status = requestHelp ? "acknowledged" : "ignored";

  // Construct the event message
  QString eventMessage = QString("Passenger has %1 the response.").arg(status);

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when the light sensor is triggered or reset in an
 * elevator.
 * @param elevator Pointer to the elevator where the light sensor event
 * occurred.
 */
void MainWindow::onLightSensorTriggered(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  // Determine the light sensor status
  QString status =
      elevator->getLightSensorTriggeredStatus() ? "activated" : "deactivated";

  // Construct the event message
  QString eventMessage = QString("Light sensor was %1.").arg(status);

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when the overload sensor is triggered or reset in an
 * elevator.
 * @param elevator Pointer to the elevator where the overload sensor event
 * occurred.
 */
void MainWindow::onOverloadSensorTriggered(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  QString eventMessage;

  // Determine if the simulation is running to decide the event message
  if (!simulationRunning) {
    // Get the overload sensor status
    QString status =
        elevator->getOverloadTriggeredStatus() ? "activated" : "deactivated";
    eventMessage = QString("Overload sensor was %1.").arg(status);
  } else {
    eventMessage = "Overload sensor was triggered during simulation.";
  }

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when the open door button is pressed inside an elevator.
 * @param elevator Pointer to the elevator where the button was pressed.
 */
void MainWindow::onOpenButtonPressed(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  QString eventMessage = "Open door button was pressed by the passenger.";

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when the close door button is pressed inside an elevator.
 * @param elevator Pointer to the elevator where the button was pressed.
 */
void MainWindow::onCloseButtonPressed(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  QString eventMessage = "Close door button was pressed by the passenger.";

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when the help button is pressed inside an elevator.
 * @param elevator Pointer to the elevator where the button was pressed.
 */
void MainWindow::onHelpButtonPressed(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  QString eventMessage = "Help button was pressed by the passenger.";

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when a fire event is received by an elevator.
 * @param elevator Pointer to the elevator that received the fire event.
 */
void MainWindow::onFireEventReceived(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  QString eventMessage = "Elevator received a fire emergency event.";

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Slot called when a power outage event is received by an elevator.
 * @param elevator Pointer to the elevator that received the power outage event.
 */
void MainWindow::onPowerOutageEventReceived(Elevator *elevator) {
  int id = elevator->getId() - 1; // Adjust ID to zero-based index

  QString eventMessage = "Elevator received a power outage event.";

  // Log the event for the elevator
  logElevatorEvent(id, eventMessage);
}

/**
 * @brief Updates the safety services status label and logs related events.
 * @param elevator Pointer to the elevator associated with the status update.
 * @param status The new status text to display and log.
 */
void MainWindow::updateSafetyServicesStatus(Elevator *elevator,
                                            const QString &status) {
  // Update the safety services status label in the UI
  safetyServicesStatusLabel->setText("Status: " + status);

  // Determine the log message based on the status
  QString logMessage;
  if (status == "Received") {
    logMessage = "Safety Services requesting a response.";
  } else if (status == "Confirmed") {
    logMessage = "Safety Services acknowledged the response.";
  } else if (status == "Calling 911") {
    logMessage = "Safety Services calling 911.";
  }

  // Log the event in the elevator's log if a valid message exists
  if (!logMessage.isEmpty()) {
    int id = elevator->getId() - 1; // Adjust ID to zero-based index
    logElevatorEvent(id, logMessage);
  }
}

/**
 * @brief Slot called when the elevator is simulating an on-board alert.
 * @param elevator Pointer to the elevator associated with the warning.
 * @param eventType Integer representing the warning being displayed.
 *
 * This function displays a warning message to simulate on-board alerts such as
 * light sensor obstruction or overload sensor triggers.
 */
void MainWindow::onElevatorWarning(Elevator *elevator, int eventType) {
  (void)elevator; // Remove build warnings
  QString title;
  QString message;

  switch (eventType) {
  case 0:
    title = "Light Sensor";
    message = "Clear Door Obstruction <Audible Warning>";
    break;

  case 1:
    title = "Overload Sensor";
    message = "Reduce Elevator Load <Audible Warning>";
    break;

  default:
    return;
  }

  // Simulate the warning
  QMessageBox::warning(this, title, message);
}

/**
 * @brief Sets up the user interface elements.
 *
 * This function creates the main layout and adds it to the central widget.
 * The main layout is composed of the header, center, status, and footer
 * layouts.
 */
void MainWindow::setupInterface() {
  // Set the window title
  setWindowTitle("Elevator System Simulator");

  // Create the central widget and set it as the central widget of the main
  // window
  centralWidget = new QWidget(this);
  setCentralWidget(centralWidget);

  // Header layout containing the simulation time label
  QHBoxLayout *headerLayout = new QHBoxLayout();
  timeLabel = new QLabel("Simulation Time: 0", this);
  headerLayout->addWidget(timeLabel);
  headerLayout->addStretch();

  // Create the elevators layout
  QHBoxLayout *elevatorsLayout = new QHBoxLayout();
  setupElevators(elevatorsLayout);

  // Event Control Group Box
  QGroupBox *eventControlGroupBox = new QGroupBox("Event Control", this);
  QVBoxLayout *eventControlLayout = new QVBoxLayout(eventControlGroupBox);

  // --- Fire Event Controls ---
  QGroupBox *fireEventGroupBox = new QGroupBox("Fire", this);
  QGridLayout *fireEventLayout = new QGridLayout(fireEventGroupBox);

  fireEventCheckBox = new QCheckBox("Enabled", this);

  fireEventTimeSpinBox = new QSpinBox(this);
  fireEventTimeSpinBox->setRange(0, 600);
  fireEventTimeSpinBox->setSuffix(" s");
  fireEventTimeSpinBox->setEnabled(false);

  fireEventFloorComboBox = new QComboBox(this);
  for (int floor = 1; floor <= numFloors; ++floor) {
    fireEventFloorComboBox->addItem(QString::number(floor));
  }
  fireEventFloorComboBox->setCurrentIndex(0);
  fireEventFloorComboBox->setEnabled(false);

  fireEventLayout->addWidget(fireEventCheckBox, 0, 0, 1, 2);
  fireEventLayout->addWidget(fireEventFloorComboBox, 0, 2);
  fireEventLayout->addWidget(fireEventTimeSpinBox, 0, 3);
  fireEventGroupBox->setLayout(fireEventLayout);

  // Connect fire event checkbox to enable/disable time and floor spin boxes
  connect(fireEventCheckBox, &QCheckBox::toggled, this, [=](bool checked) {
    fireEventTimeSpinBox->setEnabled(checked);
    fireEventFloorComboBox->setEnabled(checked);
  });

  // --- Power Outage Event Controls ---
  QGroupBox *powerOutageGroupBox = new QGroupBox("Power Outage", this);
  QGridLayout *powerOutageLayout = new QGridLayout(powerOutageGroupBox);

  powerOutageCheckBox = new QCheckBox("Enabled", this);

  powerOutageTimeSpinBox = new QSpinBox(this);
  powerOutageTimeSpinBox->setRange(0, 600);
  powerOutageTimeSpinBox->setSuffix(" s");
  powerOutageTimeSpinBox->setEnabled(false);

  powerOutageLayout->addWidget(powerOutageCheckBox, 0, 0, 1, 3);
  powerOutageLayout->addWidget(powerOutageTimeSpinBox, 0, 4);
  powerOutageGroupBox->setLayout(powerOutageLayout);

  // Connect power outage checkbox to enable/disable time spin box
  connect(powerOutageCheckBox, &QCheckBox::toggled, this,
          [=](bool checked) { powerOutageTimeSpinBox->setEnabled(checked); });

  // Add event control groups to the event control layout
  eventControlLayout->addWidget(fireEventGroupBox);
  eventControlLayout->addWidget(powerOutageGroupBox);

  // Safety Services Group Box
  QGroupBox *safetyServicesGroupBox = new QGroupBox("Safety Services", this);
  QVBoxLayout *safetyServicesLayout = new QVBoxLayout(safetyServicesGroupBox);

  safetyServicesStatusLabel = new QLabel("Status: Standby", this);
  safetyServicesLayout->addWidget(safetyServicesStatusLabel);

  // Building Control Layout (Event Controls and Safety Services)
  QVBoxLayout *buildingControlLayout = new QVBoxLayout();
  buildingControlLayout->addWidget(eventControlGroupBox);
  buildingControlLayout->addWidget(safetyServicesGroupBox);

  // Center layout containing the elevators layout
  QHBoxLayout *centerLayout = new QHBoxLayout();
  centerLayout->addLayout(elevatorsLayout);

  // Footer layout containing control buttons
  QHBoxLayout *footerLayout = new QHBoxLayout();
  startButton = new QPushButton("Start", this);
  resetButton = new QPushButton("Reset", this);

  footerLayout->addStretch();
  footerLayout->addWidget(startButton);
  footerLayout->addWidget(resetButton);

  // Passenger inputs and controls
  QHBoxLayout *statusLayout = new QHBoxLayout();
  setupPassengerControls(statusLayout);
  statusLayout->addLayout(buildingControlLayout);

  // Main layout assembling all parts together
  QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
  mainLayout->addLayout(headerLayout);
  mainLayout->addLayout(centerLayout);
  mainLayout->addLayout(statusLayout);
  mainLayout->addLayout(footerLayout);

  // Adjust the size of the main window to fit the content
  adjustSize();
}

/**
 * @brief Sets up the elevators layout, including state displays, controls, and
 * logs.
 * @param elevatorsLayout Pointer to the layout where elevator widgets will be
 * added.
 */
void MainWindow::setupElevators(QHBoxLayout *elevatorsLayout) {
  // Get the list of elevators from the control system
  const std::vector<Elevator *> &elevators =
      elevatorControlSystem.getElevators();

  // Create UI elements for each elevator
  for (Elevator *elevator : elevators) {
    int id = elevator->getId();

    // --- Elevator State Display ---
    QGroupBox *elevatorStateGroupBox = new QGroupBox("State", this);
    elevatorStateGroupBox->setFixedSize(150, 150);
    QVBoxLayout *stateLayout = new QVBoxLayout(elevatorStateGroupBox);

    // Floor label
    QLabel *floorLabel =
        new QLabel(QString::number(elevator->getCurrentFloor()), this);
    QFont floorFont = floorLabel->font();
    floorFont.setPointSize(36);
    floorFont.setBold(true);
    floorLabel->setFont(floorFont);
    floorLabel->setAlignment(Qt::AlignCenter);

    // Direction label
    QLabel *directionLabel = new QLabel(this);
    QFont directionFont = directionLabel->font();
    directionFont.setPointSize(24);
    directionFont.setBold(true);
    directionLabel->setFont(directionFont);
    directionLabel->setAlignment(Qt::AlignCenter);

    // Door status label
    QLabel *doorStatusLabel = new QLabel(this);
    QFont doorStatusFont = doorStatusLabel->font();
    doorStatusFont.setPointSize(18);
    doorStatusLabel->setFont(doorStatusFont);
    doorStatusLabel->setAlignment(Qt::AlignCenter);

    // Add labels to the state layout
    stateLayout->addWidget(floorLabel);
    stateLayout->addWidget(directionLabel);
    stateLayout->addWidget(doorStatusLabel);

    // Update the label values
    updateElevatorDirection(directionLabel, elevator->getDirection());
    updateElevatorDoorState(doorStatusLabel, elevator->getDoorState());

    // Store labels for updating later
    elevatorFloorLabels.append(floorLabel);
    elevatorDirectionSymbols.append(directionLabel);
    elevatorDoorStatusLabels.append(doorStatusLabel);

    // --- Elevator Controls ---
    QGroupBox *elevatorControlsGroupBox = new QGroupBox("Controls", this);
    QVBoxLayout *controlsLayout = new QVBoxLayout(elevatorControlsGroupBox);

    QPushButton *overloadButton = new QPushButton("Overload", this);
    QPushButton *lightSensorButton = new QPushButton("Light Sensor", this);
    QPushButton *helpButton = new QPushButton("Request Help", this);

    // Connect buttons to elevator slots
    connect(overloadButton, &QPushButton::clicked, this,
            [elevator]() { elevator->setOverloadTriggered(); });
    connect(lightSensorButton, &QPushButton::clicked, this,
            [elevator]() { elevator->setLightSensorTriggered(); });
    connect(helpButton, &QPushButton::clicked, this,
            [elevator]() { elevator->setRequestHelp(); });

    // Add buttons to the controls layout
    controlsLayout->addWidget(overloadButton);
    controlsLayout->addWidget(lightSensorButton);
    controlsLayout->addWidget(helpButton);

    // Store control buttons for reference
    ElevatorControls controls;
    controls.elevatorOverloadTriggeredButton = overloadButton;
    controls.elevatorLightSensorTriggeredButton = lightSensorButton;
    controls.elevatorHelpButton = helpButton;
    elevatorControlButtons.append(controls);

    // --- Elevator Logs ---
    QGroupBox *elevatorLogGroupBox = new QGroupBox("Logs", this);
    elevatorLogGroupBox->setSizePolicy(QSizePolicy::Preferred,
                                       QSizePolicy::Preferred);
    QVBoxLayout *elevatorLogLayout = new QVBoxLayout(elevatorLogGroupBox);

    QListWidget *elevatorLogWidget = new QListWidget(this);
    elevatorLogWidgets.append(elevatorLogWidget);

    // Add log widget to the log layout
    elevatorLogLayout->addWidget(elevatorLogWidget);

    // --- Assemble the Elevator Group ---
    QHBoxLayout *hLayout = new QHBoxLayout();
    hLayout->addWidget(elevatorStateGroupBox);
    hLayout->addWidget(elevatorControlsGroupBox);

    QGroupBox *elevatorGroupBox =
        new QGroupBox(QString("Elevator %1").arg(id), this);
    elevatorGroupBox->setSizePolicy(QSizePolicy::Preferred,
                                    QSizePolicy::Expanding);
    QVBoxLayout *elevatorGroupLayout = new QVBoxLayout(elevatorGroupBox);

    elevatorGroupLayout->addLayout(hLayout);
    elevatorGroupLayout->addWidget(elevatorLogGroupBox);

    // Add the elevator group to the main elevators layout
    elevatorsLayout->addWidget(elevatorGroupBox);
  }
}

/**
 * @brief Sets up the passenger controls layout for the main window.
 * @param layout Pointer to the layout where passenger controls will be added.
 */
void MainWindow::setupPassengerControls(QHBoxLayout *layout) {
  // Create a group box to hold all passenger controls
  QGroupBox *passengerControlsGroupBox =
      new QGroupBox("Passenger Controls", this);
  QGridLayout *passengerControlsLayout =
      new QGridLayout(passengerControlsGroupBox);
  passengerControlsLayout->setSpacing(10);

  // Create controls for each passenger
  for (int i = 0; i < maxPassengers; ++i) {
    // Create a group box for each passenger
    QGroupBox *passengerGroupBox =
        new QGroupBox(QString("Passenger %1").arg(i + 1), this);
    PassengerInput input;

    // Enable checkbox
    input.enableCheckBox = new QCheckBox("Enabled", passengerGroupBox);
    input.enableCheckBox->setChecked(false);

    // Request time spin box
    input.timeSpinBox = new QSpinBox(passengerGroupBox);
    input.timeSpinBox->setRange(0, 600);
    input.timeSpinBox->setSuffix(" s");
    input.timeSpinBox->setEnabled(false);

    // Starting floor combo box
    input.startFloorComboBox = new QComboBox(passengerGroupBox);
    for (int floor = 1; floor <= numFloors; ++floor) {
      input.startFloorComboBox->addItem(QString::number(floor));
    }
    input.startFloorComboBox->setCurrentIndex(0);
    input.startFloorComboBox->setEnabled(false);
    input.startFloorComboBox->setSizePolicy(QSizePolicy::Preferred,
                                            QSizePolicy::Fixed);
    input.startFloorComboBox->setSizeAdjustPolicy(QComboBox::AdjustToContents);

    // Destination floor combo box
    input.destFloorComboBox = new QComboBox(passengerGroupBox);
    input.destFloorComboBox->setEnabled(false);
    input.destFloorComboBox->setSizePolicy(QSizePolicy::Preferred,
                                           QSizePolicy::Fixed);
    input.destFloorComboBox->setSizeAdjustPolicy(QComboBox::AdjustToContents);

    // Direction radio buttons
    input.upRadioButton = new QRadioButton("Up", passengerGroupBox);
    input.downRadioButton = new QRadioButton("Down", passengerGroupBox);
    input.upRadioButton->setChecked(true);
    input.upRadioButton->setEnabled(false);
    input.downRadioButton->setEnabled(false);

    // Direction button group
    input.directionButtonGroup = new QButtonGroup(passengerGroupBox);
    input.directionButtonGroup->addButton(input.upRadioButton,
                                          ElevatorDirection::UP);
    input.directionButtonGroup->addButton(input.downRadioButton,
                                          ElevatorDirection::DOWN);

    // Action checkboxes
    input.openDoorActionCheckBox =
        new QCheckBox("Open Door", passengerGroupBox);
    input.openDoorActionCheckBox->setEnabled(false);
    input.closeDoorActionCheckBox =
        new QCheckBox("Close Door", passengerGroupBox);
    input.closeDoorActionCheckBox->setEnabled(false);
    input.helpActionCheckBox = new QCheckBox("Call Help", passengerGroupBox);
    input.helpActionCheckBox->setEnabled(false);

    // Layout for start floor and direction
    QHBoxLayout *startFloorLayout = new QHBoxLayout();
    startFloorLayout->setSpacing(5);
    startFloorLayout->addWidget(input.startFloorComboBox,
                                1); // Stretch factor of 1
    startFloorLayout->addWidget(input.upRadioButton);
    startFloorLayout->addWidget(input.downRadioButton);
    startFloorLayout->addWidget(input.destFloorComboBox,
                                1); // Stretch factor of 1

    // Grid layout for passenger controls
    QGridLayout *gridLayout = new QGridLayout(passengerGroupBox);
    gridLayout->setContentsMargins(5, 5, 5, 5);
    gridLayout->setSpacing(5);

    // Add enable checkbox and time spin box
    gridLayout->addWidget(input.enableCheckBox, 0, 0, Qt::AlignLeft);
    gridLayout->addWidget(input.timeSpinBox, 0, 1, Qt::AlignRight);

    // Add start floor layout
    gridLayout->addLayout(startFloorLayout, 1, 0, 1, 2);
    gridLayout->setRowMinimumHeight(2, 10);

    // Layout for action checkboxes
    QHBoxLayout *actionButtonsLayout = new QHBoxLayout();
    actionButtonsLayout->addWidget(input.openDoorActionCheckBox);
    actionButtonsLayout->addWidget(input.closeDoorActionCheckBox);
    actionButtonsLayout->addWidget(input.helpActionCheckBox);

    // Add action buttons layout to grid layout
    gridLayout->addLayout(actionButtonsLayout, 3, 0, 1, 2);

    // Set layout to passenger group box
    passengerGroupBox->setLayout(gridLayout);

    // Add passenger group box to the main passenger controls layout
    passengerControlsLayout->addWidget(passengerGroupBox, i / 2, i % 2);

    // Append the input to the passengerInputs list
    passengerInputs.append(input);

    // Connect signals and slots for passenger inputs
    connect(input.enableCheckBox, &QCheckBox::toggled, this, [=](bool checked) {
      input.timeSpinBox->setEnabled(checked);
      input.startFloorComboBox->setEnabled(checked);
      input.destFloorComboBox->setEnabled(checked);
      input.upRadioButton->setEnabled(checked);
      input.downRadioButton->setEnabled(checked);
      input.openDoorActionCheckBox->setEnabled(checked);
      input.closeDoorActionCheckBox->setEnabled(checked);
      input.helpActionCheckBox->setEnabled(checked);

      if (checked) {
        startingFloorChanged(i);
      } else {
        // Clear destination floor and reset actions when disabled
        input.destFloorComboBox->clear();
        input.openDoorActionCheckBox->setChecked(false);
        input.closeDoorActionCheckBox->setChecked(false);
        input.helpActionCheckBox->setChecked(false);
      }
    });

    connect(input.startFloorComboBox,
            QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [=]() { startingFloorChanged(i); });

    connect(input.upRadioButton, &QRadioButton::toggled, this,
            [=](bool) { directionChanged(i); });

    connect(input.downRadioButton, &QRadioButton::toggled, this,
            [=](bool) { directionChanged(i); });
  }

  // Add the passenger controls group box to the main layout
  layout->addWidget(passengerControlsGroupBox);
}

/**
 * @brief Connects signals and slots for UI elements and simulation components.
 */
void MainWindow::setupSignals() const {
  // Connect button signals to MainWindow slots
  connect(startButton, &QPushButton::clicked, this,
          &MainWindow::startSimulation);
  connect(resetButton, &QPushButton::clicked, this,
          &MainWindow::resetSimulation);

  // Connect ElevatorControlSystem signals to MainWindow slots
  connect(&elevatorControlSystem, &ElevatorControlSystem::simulationTimeUpdated,
          this, &MainWindow::updateSimulation);
  connect(&elevatorControlSystem, &ElevatorControlSystem::elevatorStatusChanged,
          this, &MainWindow::onElevatorStatusChanged);
  connect(&elevatorControlSystem, &ElevatorControlSystem::simulationStopped,
          this, &MainWindow::onSimulationStopped);
  connect(&elevatorControlSystem,
          &ElevatorControlSystem::passengerBoardedElevator, this,
          &MainWindow::onPassengerBoardedElevator);
  connect(&elevatorControlSystem,
          &ElevatorControlSystem::passengerExitedElevator, this,
          &MainWindow::onPassengerExitedElevator);
  connect(&elevatorControlSystem,
          &ElevatorControlSystem::updateSafetyServicesStatus, this,
          &MainWindow::updateSafetyServicesStatus);

  // Connect Elevator signals to MainWindow slots
  const std::vector<Elevator *> &elevators =
      elevatorControlSystem.getElevators();
  for (Elevator *elevator : elevators) {
    connect(elevator, &Elevator::passengerSelectedFloorSignal, this,
            &MainWindow::onPassengerSelectedFloor);
    connect(elevator, &Elevator::requestHelpSignal, this,
            &MainWindow::onRequestHelpUpdate);
    connect(elevator, &Elevator::lightSensorSignal, this,
            &MainWindow::onLightSensorTriggered);
    connect(elevator, &Elevator::overloadSensorSignal, this,
            &MainWindow::onOverloadSensorTriggered);
    connect(elevator, &Elevator::openButtonPressed, this,
            &MainWindow::onOpenButtonPressed);
    connect(elevator, &Elevator::closeButtonPressed, this,
            &MainWindow::onCloseButtonPressed);
    connect(elevator, &Elevator::helpButtonPressed, this,
            &MainWindow::onHelpButtonPressed);
    connect(elevator, &Elevator::fireEventReceived, this,
            &MainWindow::onFireEventReceived);
    connect(elevator, &Elevator::powerOutageEventReceived, this,
            &MainWindow::onPowerOutageEventReceived);
    connect(elevator, &Elevator::helpRequestStatusUpdate, this,
            &MainWindow::onRequestHelpStatusUpdate);
    connect(elevator, &Elevator::displayWarning, this,
            &MainWindow::onElevatorWarning);
  }
}

/**
 * @brief Updates the elevator direction symbol in the UI.
 * @param directionLabel Pointer to the QLabel displaying the direction.
 * @param direction The current direction of the elevator (ElevatorDirection).
 */
void MainWindow::updateElevatorDirection(QLabel *directionLabel,
                                         int direction) {
  QString directionSymbol;

  switch (direction) {
  case ElevatorDirection::UP:
    directionSymbol = "↑";
    break;
  case ElevatorDirection::DOWN:
    directionSymbol = "↓";
    break;
  default:
    directionSymbol = "-";
    break;
  }

  directionLabel->setText(directionSymbol);
}

/**
 * @brief Updates the elevator door status text in the UI.
 * @param doorStatusLabel Pointer to the QLabel displaying the door status.
 * @param doorState The current door state of the elevator (DoorState).
 */
void MainWindow::updateElevatorDoorState(QLabel *doorStatusLabel,
                                         int doorState) {
  QString doorStatusText;

  switch (doorState) {
  case DoorState::DOORS_CLOSED:
    doorStatusText = "Closed";
    break;
  case DoorState::DOORS_OPENING:
    doorStatusText = "Opening";
    break;
  case DoorState::DOORS_OPEN:
    doorStatusText = "Open";
    break;
  case DoorState::DOORS_CLOSING:
    doorStatusText = "Closing";
    break;
  default:
    doorStatusText = "Unknown";
    break;
  }

  doorStatusLabel->setText(doorStatusText);
}

/**
 * @brief Updates the UI elements for a specific elevator.
 * @param id The index of the elevator (zero-based).
 * @param elevator Pointer to the elevator object.
 */
void MainWindow::updateElevatorUI(int id, Elevator *elevator) {
  // Update floor display
  elevatorFloorLabels[id]->setText(
      QString::number(elevator->getCurrentFloor()));

  // Update direction symbol
  updateElevatorDirection(elevatorDirectionSymbols[id],
                          elevator->getDirection());

  // Update door status
  updateElevatorDoorState(elevatorDoorStatusLabels[id],
                          elevator->getDoorState());
}

/**
 * @brief Logs an event message for a specific elevator.
 * @param id The index of the elevator (zero-based).
 * @param eventMessage The message to log.
 */
void MainWindow::logElevatorEvent(int id, const QString &eventMessage) {
  QString logMessage =
      QString("Time %1: %2").arg(simulationTime).arg(eventMessage);
  elevatorLogWidgets[id]->addItem(logMessage);
  elevatorLogWidgets[id]->scrollToBottom();
}

/**
 * @brief Detects and returns a description of events that occurred for the
 * elevator.
 * @param id The index of the elevator (zero-based).
 * @param elevator Pointer to the elevator object.
 * @return A QString describing the event(s) that occurred.
 */
QString MainWindow::detectElevatorEvent(int id, Elevator *elevator) {
  QString eventMessage;
  int currentState = elevator->getState();
  int previousState = elevatorPreviousStates[id];

  int currentDoorState = elevator->getDoorState();
  int previousDoorState = elevatorPreviousDoorStates[id];

  // Check for state changes
  if (currentState != previousState) {
    switch (currentState) {
    case ElevatorState::MOVING:
      eventMessage += "Elevator started moving.";
      break;
    case ElevatorState::ARRIVED:
      eventMessage += QString("Elevator arrived at floor %1.")
                          .arg(elevator->getCurrentFloor());
      break;
    case ElevatorState::IDLE:
      eventMessage += "Elevator is idle.";
      break;
    case ElevatorState::EMERGENCY:
      eventMessage += "Elevator is in emergency state.";
      break;
    case ElevatorState::EMERGENCY_MOVING:
      eventMessage += "Elevator is moving in emergency state.";
      break;
    default:
      break;
    }
  }

  // Check for door state changes
  if (currentDoorState != previousDoorState) {
    if (!eventMessage.isEmpty()) {
      eventMessage += " ";
    }
    switch (currentDoorState) {
    case DoorState::DOORS_OPENING:
      eventMessage += "Doors are opening.";
      break;
    case DoorState::DOORS_OPEN:
      eventMessage += "Doors are open.";
      break;
    case DoorState::DOORS_CLOSING:
      eventMessage += "Doors are closing.";
      break;
    case DoorState::DOORS_CLOSED:
      eventMessage += "Doors are closed.";
      break;
    default:
      break;
    }
  }

  return eventMessage;
}
