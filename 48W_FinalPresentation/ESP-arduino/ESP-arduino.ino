#include <Wire.h>
#include <LiquidCrystal.h>
#include <string.h>

#define CMPS14_address 0x60
#define CMPS14_version 0x00
#define CMPS14_CompH 0x02 
#define CMPS14_CompL 0x03

// MOTOR + ENCODER
#define Motor_forward    0
#define Motor_return     1
#define Motor_L_dir_pin  8//7
#define Motor_R_dir_pin  7//8
#define Motor_L_pwm_pin  10//9
#define Motor_R_pwm_pin  9//10

const int ENC_PIN = 3;
int targetSpeed = 255;
float RMotorFactor = 0.9; // Factor must be [0,1]
float LMotorFactor = 1.0; // Factor must be [0,1]


// ENUMS
enum Command { CMD_NONE, CMD_TURN, CMD_MOVE, 
  CMD_FIND, CMD_SET, CMD_LCD };
enum Direction { 
  DIR_NONE = -1, 
  DIR_NORTH = 0, 
  DIR_EAST = 90, 
  DIR_SOUTH = 180, 
  DIR_WEST= 270 
};

// ENUM ASSIGNMENT
struct CmdName { String name; Command cmd; };
const CmdName cmdTable[] = {
  {"Turn", CMD_TURN}, {"Move", CMD_MOVE}, {"find", CMD_FIND},
  {"set", CMD_SET},   {"LCD", CMD_LCD}
};
struct DirName { String name; Direction dir; };
const DirName dirTable[] = {
  {"North", DIR_NORTH}, {"East", DIR_EAST},
  {"South", DIR_SOUTH}, {"West", DIR_WEST}
};

Command parseCommand(const String& s) {
  for (auto &e : cmdTable) if (s.equalsIgnoreCase(e.name)) return e.cmd;
  return CMD_NONE;
}
Direction parseDirection(const String& s) {
  for (auto &e : dirTable) if (s.equalsIgnoreCase(e.name)) return e.dir;
  return DIR_NONE;
}

// LCD
LiquidCrystal lcd(37, 36, 35, 34, 33, 32);
unsigned long lastLcdPrint = 0;

//JoyStick (js)
const int JS_X = A8;
const int JS_Y = A9;
const int JS_B = 19;
int jsValues[2] = {0, 0};
bool buttonPressedFlag = false;
unsigned long lastButtonPress = 0;

int angleTol = 4;

// RunTime States
float compassOffset = 0;
bool jsControl = false;
bool prevJsControl = true;

// ### Functions ###########################################################################################################################

// Get pulses per cm
float getPpcm(int speed) {
  return 49.62 + 182.16 * exp(-0.021354 * speed);
}

void buttonPressed() {
  buttonPressedFlag = true;
}

volatile unsigned long pulseCount = 0;
void isrEncoder() {
  pulseCount++;
}

void printLines(const String (&lines)[3]);

void setup() {
  Serial.begin(9600);
  Wire.begin();
  lcd.begin(20, 4);

  //Joystick
  pinMode(JS_B, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(JS_B), buttonPressed, FALLING);
  
  //Encoder
  attachInterrupt(digitalPinToInterrupt(ENC_PIN), isrEncoder, FALLING);
  
  //Compass
  Wire.beginTransmission(CMPS14_address);
  Wire.write(0x98);
  delay(20);
  Wire.write(0x95);
  delay(20);
  Wire.write(0x99);
  delay(20);
  Wire.write(0b10000001);
  Wire.endTransmission(false);

  // Motors
  pinMode(Motor_L_dir_pin, OUTPUT);
  pinMode(Motor_R_dir_pin, OUTPUT);
  pinMode(Motor_L_pwm_pin, OUTPUT);
  pinMode(Motor_R_pwm_pin, OUTPUT);

  Serial.println("Write something to the serial monitor.");
}

// Read Register
uint8_t readReg(uint8_t addr) {
  Wire.beginTransmission(CMPS14_address);
  Wire.write(addr);
  Wire.endTransmission(false);
  Wire.requestFrom(CMPS14_address, 1, true);

  if (Wire.available() >= 1 ){
      return Wire.read();
  }
}

bool compassConnected() {
  uint8_t version = readReg(CMPS14_version);
  //Serial.print("Compass Version: ");
  //Serial.println(version);
  return version > 0 && version < 255; // 0 | 255 is no real chip
}

float getCompDegree(){ // ERROR handling
  if (!compassConnected()) { // ERROR handling
    printLines({"ERROR: Compass not  ", // ERROR handling
                "connected anymore   ", // ERROR handling
                "                    "}); // ERROR handling
    delay(5000);
    jsControl = true; // ERROR handling
    return -1; // ERROR handling
  }

  uint16_t rawValue;

  rawValue = readReg(CMPS14_CompH) << 8;
  rawValue |= readReg(CMPS14_CompL);

  return ((float) rawValue) / 10;
}

float normalize(int raw, bool invert) {
  float norm = raw / 1023.0 * 2 - 1;
  if (invert) return norm * -1;
  else return norm;
}

void handleLine(const String& text) {
  int colon_pos = text.indexOf(':');
  if (colon_pos < 0) { // ERROR handling
    printLines({"ERROR: No : in      ", // ERROR handling
                "command line        ", // ERROR handling
                "                    "}); // ERROR handling
    return; // ERROR handling
    } // ERROR handling

  String commandString = text.substring(0, colon_pos);
  String arg = text.substring(colon_pos + 1);
  arg.trim();

  if (millis() - lastLcdPrint > 200) {
    lastLcdPrint = millis();
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Command Mode");
  }

  switch (parseCommand(commandString)) {
    case CMD_TURN: {
      lcd.print(" > TURN");
      int degrees = constrain(arg.toInt(), -360, 360);
      turnBy(degrees);
      break;
    }
    case CMD_MOVE: {
     lcd.print(" > MOVE");
     int distInCm = arg.toInt();

      moveCar(distInCm);
      break;
    }
    case CMD_FIND: {
      lcd.print(" > FIND");
      lcd.setCursor(0, 1);
      lcd.print("find ");
      lcd.print(arg);
      Direction d = parseDirection(arg);

      if (d == DIR_NONE) { // ERROR handling
        printLines({"ERROR: Direction    ", // ERROR handling
                    "argument is not     ", // ERROR handling
                    "valid!              "}); // ERROR handling
        break; // ERROR handling
      }
      Serial.print("Direction: ");
      Serial.println(d);
      turnCar((float)d);
      break;
    }
    case CMD_SET: {
      lcd.print(" > SET");
      if (arg.equalsIgnoreCase("North")) {
        lcd.setCursor(0, 1);
        lcd.print("set current position");
        lcd.setCursor(0, 2);
        lcd.print("as North");
        // set:North overrides compassOffset [0,360]
        float compDegree = getCompDegree();
        if (compDegree < 0) return;
        compassOffset = compDegree;
      } else if (arg.length() > 0 && (isDigit(arg[0]) || arg[0] == '-')) {
        lcd.setCursor(0, 1);
        lcd.print("Received Speed:");
        lcd.print(arg);
        // set:<int> overrides the target speed
        targetSpeed = constrain(arg.toInt(), 0, 255);
        lcd.setCursor(0, 2);
        lcd.print("set Speed to ");
        lcd.print(targetSpeed);

      } else {
        printLines({"ERROR: set argument ", // ERROR handling
                    "not valid. Give     ", // ERROR handling
                    "North or a number ! "}); // ERROR handling
      }
      break;
    }
    case CMD_LCD:
      lcd.print(" > LCD");
      lcd.setCursor(0, 1);
      lcd.print(arg);
      break;
    default:
      printLines({"ERROR:              ", // ERROR handling
                  "unknown command!    ", // ERROR handling
                  "                    "}); // ERROR handling
  }
}

void moveCar(int distInCm) {
  float ppcm = getPpcm(targetSpeed);
  float distInPulses = abs(distInCm) * ppcm;
  
  long startEncCount = pulseCount;
  long targetEncCount = startEncCount + distInPulses;
  if (distInCm >= 0) {
    digitalWrite(Motor_L_dir_pin, Motor_forward);
    digitalWrite(Motor_R_dir_pin, Motor_forward);
  } else {
    digitalWrite(Motor_L_dir_pin, Motor_return);
    digitalWrite(Motor_R_dir_pin, Motor_return);   
  } 
  analogWrite(Motor_L_pwm_pin, targetSpeed * LMotorFactor);
  analogWrite(Motor_R_pwm_pin, targetSpeed * RMotorFactor);

  // PRINT
  lcd.setCursor(0,1);
  lcd.print("Dist (cm):");
  lcd.print(distInCm);
  lcd.setCursor(0,3);
  lcd.print("TarEnc: ");
  lcd.print(targetEncCount);
  while (targetEncCount > pulseCount) {
    lcd.setCursor(0, 2);
    lcd.print("CurEnc: ");
    lcd.print(pulseCount);
    lcd.print("     ");
    delay(3);
  }
  stopMotors();
}

void setMotorsTurn(float remaining, int pwm = targetSpeed) {
  if (remaining > 0) {
    digitalWrite(Motor_L_dir_pin, Motor_forward);
    digitalWrite(Motor_R_dir_pin, Motor_return);
  } else {
    digitalWrite(Motor_L_dir_pin, Motor_return);
    digitalWrite(Motor_R_dir_pin, Motor_forward);
  }
  analogWrite(Motor_L_pwm_pin, pwm * LMotorFactor);
  analogWrite(Motor_R_pwm_pin, pwm * RMotorFactor);
}

void stopMotors() {
  analogWrite(Motor_L_pwm_pin, 0);
  analogWrite(Motor_R_pwm_pin, 0);
}

void turnBy(float degrees) {
  float prev = getCompDegree();   // raw reading, no offset needed
  if (prev < 0) return;
  float turned = 0;               // total rotation so far, not wrapped
  unsigned long start = millis();

  lcd.setCursor(0, 1);
  lcd.print("Turn: ");
  lcd.print(degrees);

  while (true) {
    float now = getCompDegree();
    float step = now - prev;      // change since the last reading
    if (step > 180)  step -= 360; // handle the 359 -> 0 jump
    if (step < -180) step += 360;
    turned += step;
    prev = now;

    float remaining = degrees - turned;
    if (fabs(remaining) <= (float)angleTol) break;

    lcd.setCursor(0, 2);
    lcd.print("Turned: ");
    lcd.print(turned);
    lcd.print("    ");
    lcd.setCursor(0, 3);
    lcd.print("Remaining: ");
    lcd.print(remaining);
    lcd.print("    ");  

    setMotorsTurn(remaining);

    // Safety timeout
    if (millis() - start > 15000) { // ERROR handling
      printLines({"ERROR: Turn timeout!", // ERROR handling
                  "                    ", // ERROR handling
                  "                    "}); // ERROR handling
      break; // ERROR handling
    }
  }
  stopMotors();
}

void turnCar(float target) {
  float compDegree = getCompDegree();
  if (compDegree < 0) return;

  float deg  = fmod(compDegree - compassOffset + 360, 360.0);
  float diff = fmod(target - deg + 540, 360.0) - 180;   // -180..180
  turnBy(diff);
}

void loop() {

  if (buttonPressedFlag) {
    buttonPressedFlag = false;
    if (millis() - lastButtonPress > 200) {
      lastButtonPress = millis();
      
      // What button does
      jsControl = !jsControl;
    }
  }

  if (jsControl) {
    /**
    * JOYSTICK CONTROL
    */
    int jsValueX = analogRead(JS_X);
    int jsValueY = analogRead(JS_Y);

    // TODO: Check if necessary
    if (jsValueX == jsValues[0] &&
        jsValueY == jsValues[1]) {
      return;
    }

    // controlling the car with Joystick
    float xNormalized = normalize(jsValueX, false);
    float yNormalized = normalize(jsValueY, true);

    // Arcade function
    float left  = yNormalized + xNormalized;
    float right = yNormalized - xNormalized;
    float maxMag = fmaxf(fabsf(left), fmaxf(fabsf(right), 1.0f));
    left  /= maxMag;
    right /= maxMag;

    if (left > 0){
      digitalWrite(Motor_L_dir_pin, Motor_forward);
      analogWrite(Motor_L_pwm_pin, 255 * left * LMotorFactor);  
    } else{
      digitalWrite(Motor_L_dir_pin, Motor_return);
      analogWrite(Motor_L_pwm_pin, 255 * -left * LMotorFactor); 
    } 

    if (right > 0){
      digitalWrite(Motor_R_dir_pin, Motor_forward);
      analogWrite(Motor_R_pwm_pin, 255 * right * RMotorFactor);  
    } else{
      digitalWrite(Motor_R_dir_pin, Motor_return);
      analogWrite(Motor_R_pwm_pin, 255 * -right * RMotorFactor); 
    } 

    lcdJs(xNormalized, yNormalized);  
  } else {
    /**
    * COMMAND CONTROL
    */

    // Once when COMMAND Mode is started
    if (prevJsControl == true) {
      // Empty Serial buffer
      while (Serial.available()) {
        Serial.read();
      }
      // Clear LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Command Mode");
    }

    if (Serial.available() > 0) {
      String message = Serial.readStringUntil('\n');
      message.trim();                      
      Serial.print("Message received, content: ");
      Serial.println(message);

      handleLine(message);
    }
  }
  prevJsControl = jsControl;
}

// PRINT TO LCD
void lcdJs(float xN, float yN) {
  if (millis() - lastLcdPrint > 200) {
    lastLcdPrint = millis();

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("JoyStick Mode");
    lcd.setCursor(0, 1);
    lcd.print("X: ");
    lcd.print(xN * 100);
    lcd.print(" %");  
    lcd.setCursor(0, 2);
    lcd.print("Y: ");
    lcd.print(yN * 100);
    lcd.print(" %");
  }
}

// Prints 3 lines on rows 1 to 3 of the 20x4 LCD
void printLines(const String (&lines)[3]) {
  for (int i = 0; i < 3; i++) {
    String line = lines[i];
    while (line.length() < 20) line += ' ';
    lcd.setCursor(0, i + 1);
    lcd.print(line.substring(0, 20));
  }
}
