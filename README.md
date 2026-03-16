## Elevator System Simulator in Qt C++

### Assignment 3 - COMP3004

### Building and Running

1. `qmake ElevatorSystemSimulator.pro`
2. `make`
3. `./ElevatorSystemSimulator`

### Design Decisions and Use of Design Patterns

1. **Object-Oriented Design:**
   - **Modular Classes:** The system is divided into distinct classes such as `Elevator`, `ElevatorControlSystem`, and `MainWindow`, each responsible for specific functionalities.
   - **Encapsulation:** Data members are kept private, and access is provided through public methods, promoting encapsulation and reducing unintended interactions.

2. **Singleton Pattern for `ElevatorControlSystem`:**
   - **Centralized Control:** The `ElevatorControlSystem` class implements the Singleton pattern to ensure only one instance manages the elevators and simulation events throughout the application.
   - **Global Access Point:** This allows consistent access to the control system from different parts of the program without passing around instances.

3. **Observer Pattern using Qt Signals and Slots:**
   - **Event-Driven Communication:** Qt's signal and slot mechanism allows objects to communicate asynchronously, promoting loose coupling between classes.
   - **Real-Time UI Updates:** Elevators emit signals like `elevatorStatusChanged`, which are connected to slots in `MainWindow` to update the UI promptly when state changes occur.

4. **State Management with Enumerations:**
   - **Clear State Definitions:** Enums like `ElevatorState`, `DoorState`, and `ElevatorDirection` define possible states, improving code readability and maintainability.
   - **Simplified State Transitions:** State changes are managed through well-defined methods, ensuring consistent behavior and easier debugging.

5. **Use of Timers for Simulation Timing:**
   - **Controlled Timing:** QTimers are used to simulate delays for door operations (`doorOpenTimer`, `doorClosingTimer`, etc.) and to update the simulation time.
   - **Non-Blocking Operations:** Timers allow the simulation to proceed without blocking the main thread, keeping the UI responsive.

6. **Event Queues and Priority Handling:**
   - **Efficient Request Management:** Passenger requests and events are managed using priority queues and comparators, ensuring events are processed in the correct order.
   - **Emergency Handling Overriding Normal Operations:** Safety features are given priority, with emergency events interrupting normal elevator operations, aligning with safety requirements.

7. **User Interface Design:**
   - **Interactive Controls:** The UI provides controls for simulating passenger actions and triggering events, making the simulation user-friendly.
   - **Real-Time Feedback:** Visual indicators and logs provide immediate feedback on elevator statuses and events, enhancing user understanding of the system's behavior.

### Submission Files

- `/docs`: Folder containing all the required documentation in easily accessible formats.
- `/include`: Header files for `ElevatorControlSystem`, `Elevator`, and `Enums`.
- `/src`: Implementation files for `ElevatorControlSystem` and `Elevator`
- `/ui`: Header and implementation files for `MainWindow`.
- `ElevatorSystemSimulator.pro`: Project file for the application.
- `README.md`: Summary of the application.
- `main.cpp`: Entry point for the application.

### Notes

- There is a weird bug I noticed while recording my final videos, for some reason the elevator will trigger the event that the passenger has pressed the help button, even when there isn't a passenger on board. I am not sure where that came from as I never encountered that during development. If this happens just hit reset and try again, it doesn't seem to happen all the time. Sorry!
