#include <Wire.h>
#include <Mouse.h>
#include <Keyboard.h>

#define MPU_ADDR 0x68

//НАСТРОЙКИ
const int DEADZONE = 250;
const float SENSITIVITY = 0.0015;
const unsigned long MPU_INTERVAL = 25;
const unsigned long BUTTON_DELAY = 200;

//КНОПКИ
#define BTN_G    2   // Move (G)
#define BTN_AXIS 3   // Axis X/Y/Z
#define BTN_S    4   // Scale (S)
#define BTN_R    5   // Rotate (R)

//ПЕРЕМЕННЫЕ
unsigned long lastMPUTime = 0;
unsigned long lastButtonTime = 0;

int16_t gyroX, gyroY, gyroZ;

bool lastG = HIGH, lastR = HIGH, lastS = HIGH, lastAxis = HIGH;

int axisMode = 0; 
// 0 = свободно, 1 = X, 2 = Y, 3 = Z

//СБРОС MPU (защита от зависаний)
void resetMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x80); // reset
  Wire.endTransmission(true);
  delay(100);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00); // wake
  Wire.endTransmission(true);
  delay(100);
}

void setup() {
  delay(3000);

  Wire.begin();
  Wire.setWireTimeout(3000, true);

  pinMode(BTN_G, INPUT_PULLUP);
  pinMode(BTN_R, INPUT_PULLUP);
  pinMode(BTN_S, INPUT_PULLUP);
  pinMode(BTN_AXIS, INPUT_PULLUP);

  resetMPU();

  Mouse.begin();
  Keyboard.begin();
}

void loop() {
  handleButtons();

  if (millis() - lastMPUTime >= MPU_INTERVAL) {
    lastMPUTime = millis();
    if (readMPU()) {
      controlMouse();
    }
  }
}

//ЧТЕНИЕ MPU6050
bool readMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x43);
  if (Wire.endTransmission(false) != 0) {
    resetMPU();
    return false;
  }

  if (Wire.requestFrom(MPU_ADDR, 6, true) != 6) {
    resetMPU();
    return false;
  }

  gyroX = Wire.read() << 8 | Wire.read();
  gyroY = Wire.read() << 8 | Wire.read();
  gyroZ = Wire.read() << 8 | Wire.read();

  return true;
}

//УПРАВЛЕНИЕ МЫШЬЮ
void controlMouse() {
  float gx = gyroY;
  float gy = gyroX;

  if (abs(gx) < DEADZONE) gx = 0;
  if (abs(gy) < DEADZONE) gy = 0;

  int moveX = gx * SENSITIVITY;
  int moveY = gy * SENSITIVITY;

  // защита USB
  moveX = constrain(moveX, -10, 10);
  moveY = constrain(moveY, -10, 10);

  if (moveX || moveY) {
    Mouse.move(moveX, moveY, 0);
  }
}

//КНОПКИ BLENDER
void handleButtons() {
  if (millis() - lastButtonTime < BUTTON_DELAY) return;

  bool g = digitalRead(BTN_G);
  bool r = digitalRead(BTN_R);
  bool s = digitalRead(BTN_S);
  bool a = digitalRead(BTN_AXIS);

  if (lastG == HIGH && g == LOW) {
    Keyboard.write('g');
    axisMode = 0;
    lastButtonTime = millis();
  }

  if (lastR == HIGH && r == LOW) {
    Keyboard.write('r');
    axisMode = 0;
    lastButtonTime = millis();
  }

  if (lastS == HIGH && s == LOW) {
    Keyboard.write('s');
    axisMode = 0;
    lastButtonTime = millis();
  }

  if (lastAxis == HIGH && a == LOW) {
    axisMode++;
    if (axisMode > 3) axisMode = 0;

    if (axisMode == 1) Keyboard.write('x');
    if (axisMode == 2) Keyboard.write('y');
    if (axisMode == 3) Keyboard.write('z');

    lastButtonTime = millis();
  }

  lastG = g;
  lastR = r;
  lastS = s;
  lastAxis = a;
}
