- [ ] General Guidelines
  - [X] Build quality: The car does not have any loose/hanging parts and does not fall over easily;
  - [X] Wiring quality: The wiring is done neatly, there is next to no extra length on the wires, and they don’t protrude upwards in a chaotic manner;
  - [ ] Motor Calibration: The car moves in a straight line without noticeable drift towards right or left (test: drive 50 cm straight with 5 cm maximum drift to left/right);
  - [ ] Encoder Control: The car drives the selected distance of 10 cm or 50 cm forwards and backwards using encoder feedback;
  - [ ] Mode Switching: The car can switch between joystick and ESP-controlled mode using a button;

- [X] Compass:
  - [X] Calibration and Accuracy: The initial compass reading is recorded and used to calculate the offset, which is then applied to future readings;

- [X] Joystick Control:
  - [X] Drive: The car can be driven with the joystick and the direction and speed change based on joystick movement;

- [ ] Webpage Control:
  - [ ] Distance Control: The car drives the selected direction and distance of 10 cm or 50 cm;
  - [X] Compass-Based Turning: The car turns accurately when giving the commands from the webpage (within a ±5° tolerance) either CCW or CW;
  - [X] Find North, South, West or East Buttons: The car rotates to face the correct direction when button on the webpage is pressed..;
  - [ ] Set Speed Text box: The car speed is set to value written to text box and validated before sending. An error is shown if needed..;

- [ ] LCD Display:
  - [ ] Mode: Displays the current mode (ESP/Joystick);
  - [ ] Compass: For both modes, display compass degree and direction (N, NE, E…);
  - [ ] Encoder: For both modes display pulse counts and distances (cm’s) traveled for both wheels;
  - [ ] Joystick values: Displays analog values for both joystick axes (only in joystick mode);
  - [ ] ESP commands: Displays the latest command given from ESP (only in ESP mode);

- [ ] Error Handling:
  - [ ] Error Handling: Implemented one of the options. Error is displayed on the LCD..;

- [ ] Being late for groups presentation time:
  - [ ] - 5p

---------------------------------------------------------------------------------------------------------------------------------------------

- [X] Guideline 1 
  - [X] The initial value of the compass is read from the setup function;
  - [X] The offset is being well calculated ( 0/360 - initial_value);
  - [X] The offset calculation is dynamic (no hardcoded values);
  - [X] Ensure that North reads close to 0/360; East 90; West 270 and South 180;
        
- [ ] Guideline 2
  - [X] There is a textbox in the webpage to insert the desired speed;
  - [X] The speed value is sent to the car via UART;
  - [ ] Warning or popup next to the box if the input is incorrect;
  - [ ] Distances were changed to 10 cm and 50 cm;
  - [X] There are buttons working for find East, West and South;

- [ ] Guideline 3
  - [ ] The code is all into one program;
  - [ ] Direction and speed should change depending on how you use the joystick;
  - [ ] Driving via ESP should work;
  - [ ] When the joystick is pressed, the way of driving the car should change (ESP or joystick);
  - [ ] Printing onto LCD:
    - [ ] The current mode of driving the car (ESP/joystick); 
    - [ ] Compass degree and direction onto LCD (both modes);
    - [ ] Pulse counts and distances travelled onto LCD (for both wheels and for both modes);

- [ ] Guideline 4
  - [ ] There is an error handling in the code;
  - [ ] All the lines related to error handling commented with  "// ERROR handling";

- [ ] Guideline 5
  - [ ] The code is clean and has no unnecessary parts;
  - [X] The code is divided into separate functions (ex.:drive, turn, etc.);
  - [X] The code uses sensible variable names;
  - [ ] The code has comments explaining the key parts of it;


