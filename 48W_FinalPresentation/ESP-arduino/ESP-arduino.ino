#include <Wire.h>
#include <LiquidCrystal.h>
#include <string.h>

#define CMPS14_address 0x60
#define CompH 0x02 
#define CompL 0x03

#define Motor_forward    0
#define Motor_return     1
#define Motor_L_dir_pin  7
#define Motor_R_dir_pin  8
#define Motor_L_pwm_pin  9
#define Motor_R_pwm_pin  10

// ENUMS
enum Command { CMD_NONE, CMD_TURN, CMD_MOVE, 
  CMD_FIND, CMD_SET, CMD_LCD };
enum Direction { DIR_NONE, DIR_NORTH, DIR_EAST, 
  DIR_SOUTH, DIR_WEST };

// ENUM ASSIGNMENT
struct CmdName { const char* name; Command cmd; };
const CmdName cmdTable[] = {
  {"Turn", CMD_TURN}, {"Move", CMD_MOVE}, {"find", CMD_FIND},
  {"set", CMD_SET},   {"LCD", CMD_LCD}
};
struct DirName { const char* name; Direction dir; };
const DirName dirTable[] = {
  {"North", DIR_NORTH}, {"East", DIR_EAST},
  {"South", DIR_SOUTH}, {"West", DIR_WEST}
};

Command parseCommand(const char* s) {
  for (auto &e : cmdTable) if (strcasecmp(s, e.name) == 0) return e.cmd;
  return CMD_NONE;
}
Direction parseDirection(const char* s) {
  for (auto &e : dirTable) if (strcasecmp(s, e.name) == 0) return e.dir;
  return DIR_NONE;
}

// COMMANDS
char line[40];
uint8_t len = 0;
void pollSerial() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      line[len] = '\0';
      if (len > 0) handleLine(line);
      len = 0;
    } else if (len < sizeof(line) - 1) {
      line[len++] = c;
    }
  }
}

// LCD
LiquidCrystal lcd(37, 36, 35, 34, 33, 32);
unsigned long lastLcdPrint = 0;

// MOTOR + ENCODER
const int targetSpeed = 255;
const int ENC_PIN = 3;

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
bool jsControl = true;
bool prevJsControl = true;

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
  
uint8_t readReg(uint8_t addr) {
  Wire.beginTransmission(CMPS14_address);
  Wire.write(addr);
  Wire.endTransmission(false);
  Wire.requestFrom(CMPS14_address, 1, true);

  if (Wire.available() >= 1 ){
      return Wire.read();
  }
}

float getCompDegree(){
  uint16_t rawValue;

  rawValue = readReg(CompH) << 8;
  rawValue |= readReg(CompL);

  return ((float) rawValue) / 10;
}

float normalize(int raw, bool invert) {
  float norm = raw / 1023.0 * 2 - 1;
  if (invert) return norm * -1;
  else return norm;
}

void handleLine(const String& text) {
  char* colon = strchr(text, ':');
  if (!colon) { Serial.println("ERR: no ':'"); return; }
  *colon = '\0';                    // text is now the command name
  char* arg = colon + 1;            // everything after the colon

  switch (parseCommand(text)) {
    case CMD_TURN: {
      int degrees = atoi(arg);
      // run the turn code
      break;
    }
    case CMD_MOVE: {
      int distInCm = atoi(arg);
      float ppcm = getPpcm(targetSpeed);
      float distInPulses = abs(distInCm) * ppcm;
      move(distInPulses)
      break;
    }
    case CMD_FIND: {
      Direction d = parseDirection(arg);
      if (d == DIR_NONE) Serial.println("ERR: direction");
      break;
    }
    case CMD_SET: {
      if (arg.equalsIgnoreCase("North")) {
        // set:North overrides compassOffset [0,360]
        compassOffset = getCompDegree();
      } else if (arg.length() > 0 && (isDigit(arg[0]) || arg[0] == '-')) {
        // set:<int> overrides the target speed
        targetSpeed = constrain(arg.toInt(), 0, 255);
      } else {
        Serial.println("ERR: set needs North or a number");
      }
      break;
    }
    case CMD_LCD:
      lcd.setCursor(0, 1);
      lcd.print(arg);
      break;
    default:
      Serial.println("ERR: unknown command");
  }
}

void move(int pulses) {
  long startEncCount = pulseCount;
  long targetEncCount = startEncCount + pulses;
  if (distInCm > 0) {
    digitalWrite(Motor_L_dir_pin, Motor_forward);
    digitalWrite(Motor_R_dir_pin, Motor_forward);
  } else {
    digitalWrite(Motor_L_dir_pin, Motor_return);
    digitalWrite(Motor_R_dir_pin, Motor_return);   
  } 
  analogWrite(Motor_L_pwm_pin, targetSpeed);
  analogWrite(Motor_R_pwm_pin, targetSpeed);

  // Print
  lcd.clear();
  lcd.setCursor(0,1);
  lcd.print("Dist (cm):");
  lcd.print(distInCm);
  lcd.setCursor(0,4);
  lcd.print("TarEnc: ");
  lcd.print(targetEncCount);
  while (targetEncCount > pulseCount) {
    lcd.setCursor(0, 3);
    lcd.print("CurEnc: ");
    lcd.print(pulseCount);
    lcd.print("     ");
    delay(3);
  }
  analogWrite(Motor_L_pwm_pin, 0);
  analogWrite(Motor_R_pwm_pin, 0);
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

    if (jsValueX == jsValues[0] &&
        jsValueY == jsValues[1]) {
      return;
    }

    // controlling the car with Joystick
    float xNormalized = normalize(jsValueX, true);
    float yNormalized = normalize(jsValueY, true);

    float left  = yNormalized + xNormalized;
    float right = yNormalized - xNormalized;
    float maxMag = fmaxf(fabsf(left), fmaxf(fabsf(right), 1.0f));
    left  /= maxMag;
    right /= maxMag;

    if (left > 0){
      digitalWrite(Motor_L_dir_pin, Motor_forward);
      analogWrite(Motor_L_pwm_pin, 255 * left);  
    } else{
      digitalWrite(Motor_L_dir_pin, Motor_return);
      analogWrite(Motor_L_pwm_pin, 255 * -left); 
    } 

    if (right > 0){
      digitalWrite(Motor_R_dir_pin, Motor_forward);
      analogWrite(Motor_R_pwm_pin, 255 * right);  
    } else{
      digitalWrite(Motor_R_dir_pin, Motor_return);
      analogWrite(Motor_R_pwm_pin, 255 * -right); 
    } 

    lcdJs(xNormalized, yNormalized);  
  } else {
    /**
    * COMMAND CONTROL
    */

    // Empty Serial buffer when first change to ESP Mode
    if (prevJsControl == true) {
      while (Serial.available()) {
        Serial.read();
      }
    }

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Command Mode");

    if (Serial.available() > 0) {
      String message = Serial.readStringUntil('\n');
      message.trim();                      
      Serial.print("Message received, content: ");
      Serial.println(message);

      handleLine(message);


      // TODO: Remove:
      else if (find_pos > -1) {
        Serial.println("Command = find");
        if (colon_pos > -1) {
          int north_pos = message.indexOf("North");
          if (north_pos > -1) {
              while (true) {
              float deg = getCompDegree();
              float diff = 360 - deg;

              if (abs(diff) > angleTol) {
                diff = fmod(diff + 540, 360.0) - 180;
                
                if (diff < 0) {
                  digitalWrite(Motor_L_dir_pin, Motor_forward);
                  digitalWrite(Motor_R_dir_pin, Motor_return);
                  analogWrite(Motor_L_pwm_pin, 100);
                  analogWrite(Motor_R_pwm_pin, 100);
                } else {
                  digitalWrite(Motor_L_dir_pin, Motor_return);
                  digitalWrite(Motor_R_dir_pin, Motor_forward);
                  analogWrite(Motor_L_pwm_pin, 100);
                  analogWrite(Motor_R_pwm_pin, 100);

                }
              } else {
                  analogWrite(Motor_L_pwm_pin, 0);
                  analogWrite(Motor_R_pwm_pin, 0);
                  break;
              }
            }
          }
        }
      }
      else if (degree_pos > -1) {
        Serial.println("Command = Turn");
        if (colon_pos > -1) {
          String stat = message.substring(colon_pos + 1);
          stat.trim();
          int targetDegree = stat.toInt();

          float prevDeg = fmod(getCompDegree() - compassOffset + 360, 360.0);
          float turned = 0;

          lcd.clear();
          lcd.setCursor(0, 3);
          lcd.print("TarDeg: ");
          lcd.print(targetDegree);
          int printCounter = 0;
          while (true) {
            float deg = fmod(getCompDegree() - compassOffset + 360, 360.0);
            
            float step = deg - prevDeg;
            if (step > 180) step -= 360;
            if (step < -180) step += 360;
            turned += step;
            prevDeg = deg;

            float diff = targetDegree - turned;
            Serial.println(diff);

            if (abs(diff) > (float)angleTol) {

              if (diff < 0) {
                digitalWrite(Motor_L_dir_pin, Motor_forward);
                digitalWrite(Motor_R_dir_pin, Motor_return);
              } else {
                digitalWrite(Motor_L_dir_pin, Motor_return);
                digitalWrite(Motor_R_dir_pin, Motor_forward);
              }
              analogWrite(Motor_L_pwm_pin, 80);
              analogWrite(Motor_R_pwm_pin, 80);
            } else {
                analogWrite(Motor_L_pwm_pin, 0);
                analogWrite(Motor_R_pwm_pin, 0);
                Serial.println("Pls stop!");
                
                break;
            }

            // Print
            String comp = "";
            if (deg < 0 || deg > 360) comp = "nV";
            else if (deg < 23) comp = "N";
            else if (deg < 68) comp = "NE";
            else if (deg < 113) comp = "E";
            else if (deg < 158) comp = "SE";
            else if (deg < 203) comp = "S";
            else if (deg < 248) comp = "SW";
            else if (deg < 293) comp = "W";
            else if (deg < 338) comp = "NW";
            else comp = "N";

            if (printCounter > 50) {
              printCounter = 0;
              lcd.setCursor(0,0);
              lcd.print("DegDiff: ");
              lcd.print(diff);
              lcd.print("    ");
              lcd.setCursor(0,1);
              lcd.print("Compass: ");
              lcd.print(comp);
              lcd.print("     ");
              lcd.setCursor(0,2);
              lcd.print("CurDeg: ");
              lcd.print(deg);
              lcd.print("    ");
            }
            printCounter++;
          }
        }
      } 
      else {
        Serial.println("No command found, try Print:Hi, Print:Hello or LCD:text");
      }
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
