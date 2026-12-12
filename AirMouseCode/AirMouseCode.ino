/**
 * @file AirMouseCode.ino
 * @brief BLE HID Air Mouse firmware for the ESP32-C3 Super Mini and MPU6050.
 *
 * Modified from: https://github.com/IYSTREEM/ESP32-Air-Mouse
 * Key additions:
 *  - Dedicated Keyboard ESC button (HID Report ID 2)
 *  - Gyroscope cursor lock/unlock toggle button (defaults to locked on boot)
 *  - Active-LOW BLE connection status LED on GPIO8 (scroll down moved to GPIO21)
 *  - Persistent NVS gyroscope offset calibration (hold middle button on boot to recalibrate)
 */

#include <Wire.h>
#include <Preferences.h>
#include <math.h>

#include <NimBLEDevice.h>
#include <NimBLEServer.h>
#include <NimBLEHIDDevice.h>
#include <NimBLECharacteristic.h>

struct Btn;

// === Pin Configuration ===
const uint8_t BTN_ESC    = 6;   // Keyboard ESC key (active-LOW)
const uint8_t BTN_LEFT   = 5;   // Mouse left click (active-LOW)
const uint8_t BTN_UP     = 7;   // Scroll wheel up (active-LOW)
const uint8_t BTN_DOWN   = 21;  // Scroll wheel down (reassigned from GPIO8 to keep BLE LED free)
const uint8_t BTN_MIDDLE = 9;   // Mouse middle click; GPIO9 is also BOOT strapping pin (hold at boot to recalibrate)
const uint8_t BTN_RIGHT  = 20;  // Mouse right click (active-LOW)
const uint8_t BTN_LOCK   = 10;  // Toggle gyroscope cursor movement ON/OFF (active-LOW)
const uint8_t BLE_LED    = 8;   // Onboard BLE status LED (active-LOW: blinks while advertising, solid when connected)

const uint8_t I2C_SDA    = 4;
const uint8_t I2C_SCL    = 3;

// === MPU6050 I2C Interface ===
const uint8_t MPU_ADDR      = 0x68;
const uint8_t REG_PWR_MGMT1 = 0x6B;
const uint8_t REG_GYRO_CFG  = 0x1B;
const uint8_t GYRO_YOUT_H   = 0x45;
const uint8_t GYRO_ZOUT_H   = 0x47;

/**
 * Wake the MPU6050 from sleep and configure gyro full-scale range to +/-250 deg/s (FS_SEL = 0).
 */
bool initMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_PWR_MGMT1);
  Wire.write(0x00);
  if (Wire.endTransmission(true) != 0) return false;
  delay(100);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(REG_GYRO_CFG);
  Wire.write(0x00);
  if (Wire.endTransmission(true) != 0) return false;
  delay(50);

  return true;
}

/**
 * Read raw 16-bit signed angular rate values for Y and Z axes (big-endian registers).
 */
bool readGyroYZ(int16_t* gy, int16_t* gz) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(GYRO_YOUT_H);
  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom(MPU_ADDR, (uint8_t)4, (uint8_t)true) != 4) return false;

  *gy = (Wire.read() << 8) | Wire.read();
  *gz = (Wire.read() << 8) | Wire.read();
  return true;
}

// === Motion Tuning & Timing ===
float horizontalDivisor = 8.0f;
float verticalDivisor   = 5.0f;
float gyroDeadzone      = 0.8f;
float smoothFactor      = 0.25f;
bool  invertX           = false;
bool  invertY           = false;

const unsigned long DEBOUNCE_MS      = 15;
const unsigned long SCROLL_REPEAT_MS = 80;
const unsigned long BLE_BLINK_MS     = 250;

float gyroYoffset = 0, gyroZoffset = 0;
float smoothVx = 0, smoothVy = 0;

// === Input State & Debouncing ===
bool mpuActive = false;  // Starts locked on boot to prevent unintended cursor drift
bool lastLockReading = HIGH;
bool stableLockState = HIGH;
unsigned long lastLockDebounceTime = 0;

volatile bool deviceConnected = false;
unsigned long lastBleBlinkTime = 0;
bool bleLedState = false;

struct Btn {
  uint8_t pin;
  bool stableState;
  bool rawState;
  unsigned long lastChangeTime;
};

Btn escBtn      = {BTN_ESC,    false, false, 0};
Btn leftBtn     = {BTN_LEFT,   false, false, 0};
Btn rightBtn    = {BTN_RIGHT,  false, false, 0};
Btn middleBtn   = {BTN_MIDDLE, false, false, 0};
Btn scrollUpBtn = {BTN_UP,     false, false, 0};
Btn scrollDnBtn = {BTN_DOWN,   false, false, 0};

unsigned long lastScrollUpTime = 0;
unsigned long lastScrollDnTime = 0;

uint8_t currentButtonMask = 0;
const uint8_t BTN_LEFT_BIT   = 0x01;
const uint8_t BTN_RIGHT_BIT  = 0x02;
const uint8_t BTN_MIDDLE_BIT = 0x04;

/**
 * Update debounced active-LOW button state. Returns true on stable state transition.
 */
bool updateButton(Btn &btn) {
  bool reading = (digitalRead(btn.pin) == LOW);

  if (reading != btn.rawState) {
    btn.rawState = reading;
    btn.lastChangeTime = millis();
  }

  if ((millis() - btn.lastChangeTime) > DEBOUNCE_MS) {
    if (btn.stableState != btn.rawState) {
      btn.stableState = btn.rawState;
      return true;
    }
  }
  return false;
}

/**
 * Drive the active-LOW BLE status LED: solid when connected, blinking while advertising.
 */
void updateBleLed() {
  if (deviceConnected) {
    bleLedState = true;
    digitalWrite(BLE_LED, LOW);
    return;
  }

  unsigned long now = millis();
  if (now - lastBleBlinkTime >= BLE_BLINK_MS) {
    lastBleBlinkTime = now;
    bleLedState = !bleLedState;
    digitalWrite(BLE_LED, bleLedState ? LOW : HIGH);
  }
}

/**
 * Toggle cursor movement state on falling edge of BTN_LOCK.
 */
void handleLockButton() {
  bool reading = digitalRead(BTN_LOCK);

  if (reading != lastLockReading) {
    lastLockDebounceTime = millis();
  }
  lastLockReading = reading;

  if ((millis() - lastLockDebounceTime) > DEBOUNCE_MS) {
    if (reading != stableLockState) {
      stableLockState = reading;
      if (stableLockState == LOW) {
        mpuActive = !mpuActive;
        // Clear residual filter velocity so the cursor does not jump when re-enabled
        smoothVx = 0;
        smoothVy = 0;
        Serial.print("MPU6050 Movement: ");
        Serial.println(mpuActive ? "ON" : "OFF (Locked)");
      }
    }
  }
}

// === BLE HID Descriptor & Callbacks ===
static const uint8_t hidReportDescriptor[] = {
  // Report ID 1: Mouse
  0x05, 0x01,
  0x09, 0x02,
  0xA1, 0x01,
  0x85, 0x01,
  0x09, 0x01,
  0xA1, 0x00,
  0x05, 0x09,
  0x19, 0x01,
  0x29, 0x05,
  0x15, 0x00,
  0x25, 0x01,
  0x95, 0x05,
  0x75, 0x01,
  0x81, 0x02,
  0x95, 0x01,
  0x75, 0x03,
  0x81, 0x01,
  0x05, 0x01,
  0x09, 0x30,
  0x09, 0x31,
  0x09, 0x38,
  0x15, 0x81,
  0x25, 0x7F,
  0x75, 0x08,
  0x95, 0x03,
  0x81, 0x06,
  0xC0,
  0xC0,

  // Report ID 2: Keyboard (ESC)
  0x05, 0x01,
  0x09, 0x06,
  0xA1, 0x01,
  0x85, 0x02,
  0x05, 0x07,
  0x19, 0xE0,
  0x29, 0xE7,
  0x15, 0x00,
  0x25, 0x01,
  0x75, 0x01,
  0x95, 0x08,
  0x81, 0x02,
  0x95, 0x01,
  0x75, 0x08,
  0x81, 0x03,
  0x95, 0x06,
  0x75, 0x08,
  0x15, 0x00,
  0x25, 0x65,
  0x05, 0x07,
  0x19, 0x00,
  0x29, 0x65,
  0x81, 0x00,
  0xC0
};

NimBLEServer*         pServer       = nullptr;
NimBLEHIDDevice*      pHid          = nullptr;
NimBLECharacteristic* inputMouse    = nullptr;
NimBLECharacteristic* inputKeyboard = nullptr;
NimBLEAdvertising*    pAdvertising  = nullptr;

class MouseServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* srv, NimBLEConnInfo& connInfo) override {
    Serial.println("BLE central connected.");
    deviceConnected = true;
  }

  void onDisconnect(NimBLEServer* srv, NimBLEConnInfo& connInfo, int reason) override {
    deviceConnected = false;
    Serial.println("BLE central disconnected, restarting advertising.");
    pAdvertising->start();
  }
};

/**
 * Initialize NimBLE HID server, mouse/keyboard report maps, and start advertising.
 */
void setupBle() {
  NimBLEDevice::init("ESP32 Air Mouse");

  NimBLEDevice::setSecurityAuth(true, false, true);

  pServer = NimBLEDevice::createServer();
  pServer->setCallbacks(new MouseServerCallbacks());

  pHid = new NimBLEHIDDevice(pServer);

  pHid->setManufacturer("DIY");
  pHid->setPnp(0x02, 0xe502, 0xa111, 0x0210);
  pHid->setHidInfo(0x00, 0x01);
  pHid->setReportMap((uint8_t*)hidReportDescriptor, sizeof(hidReportDescriptor));

  inputMouse    = pHid->getInputReport(1);
  inputKeyboard = pHid->getInputReport(2);

  pHid->setBatteryLevel(100);
  pHid->startServices();

  pAdvertising = NimBLEDevice::getAdvertising();
  pAdvertising->setAppearance(0x03C2); // HID Mouse appearance
  pAdvertising->addServiceUUID(pHid->getHidService()->getUUID());
  pAdvertising->enableScanResponse(true);
  pAdvertising->start();

  Serial.println("BLE mouse advertising. Pair it from your computer/phone Bluetooth settings.");
}

/**
 * Transmit a 4-byte HID mouse report (buttons, dx, dy, wheel).
 */
void sendMouseReport(int8_t buttons, int8_t dx, int8_t dy, int8_t wheel) {
  if (!deviceConnected || inputMouse == nullptr) return;

  uint8_t report[4] = {
    (uint8_t)buttons,
    (uint8_t)dx,
    (uint8_t)dy,
    (uint8_t)wheel
  };

  inputMouse->setValue(report, sizeof(report));
  inputMouse->notify();
}

/**
 * Transmit an 8-byte HID keyboard boot-style report (modifier + single keycode).
 */
void sendKeyReport(uint8_t modifier, uint8_t keycode) {
  if (!deviceConnected || inputKeyboard == nullptr) return;

  uint8_t report[8] = { modifier, 0x00, keycode, 0, 0, 0, 0, 0 };
  inputKeyboard->setValue(report, sizeof(report));
  inputKeyboard->notify();
}

// === Gyroscope Calibration ===
Preferences prefs;

/**
 * Sample stationary gyro readings to compute zero-rate offsets (131 LSB / deg/s at FS_SEL=0).
 * Resets accumulation if motion exceeds stillThresholdDegS; returns false if timeout < 30 samples.
 */
bool calibrateGyro(unsigned long timeoutMs = 6000) {
  const int required = 250;
  const float stillThresholdDegS = 3.0f;

  int count = 0;
  double sumY = 0, sumZ = 0;
  int16_t prevGY = 0, prevGZ = 0;
  bool havePrev = false;
  unsigned long start = millis();

  while (count < required) {
    if (millis() - start > timeoutMs) break;

    int16_t rawGY, rawGZ;
    if (!readGyroYZ(&rawGY, &rawGZ)) { delay(3); continue; }

    if (havePrev) {
      float dGY = fabs((rawGY - prevGY) / 131.0f);
      float dGZ = fabs((rawGZ - prevGZ) / 131.0f);
      if (dGY > stillThresholdDegS || dGZ > stillThresholdDegS) {
        count = 0;
        sumY = 0;
        sumZ = 0;
      }
    }
    prevGY = rawGY;
    prevGZ = rawGZ;
    havePrev = true;

    sumY += rawGY / 131.0;
    sumZ += rawGZ / 131.0;
    count++;
    delay(3);
  }

  if (count < 30) return false;
  gyroYoffset = sumY / count;
  gyroZoffset = sumZ / count;
  return true;
}

// === Application Lifecycle & Input Handlers ===
void setup() {
  Serial.begin(115200);

  pinMode(BTN_ESC,    INPUT_PULLUP);
  pinMode(BTN_LEFT,   INPUT_PULLUP);
  pinMode(BTN_RIGHT,  INPUT_PULLUP);
  pinMode(BTN_MIDDLE, INPUT_PULLUP);
  pinMode(BTN_UP,     INPUT_PULLUP);
  pinMode(BTN_DOWN,   INPUT_PULLUP);
  pinMode(BTN_LOCK,   INPUT_PULLUP);
  pinMode(BLE_LED,    OUTPUT);
  digitalWrite(BLE_LED, HIGH);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);

  bool mpuReady = initMPU();
  if (!mpuReady) {
    Serial.println("MPU6050 not found. Check wiring (SDA=GPIO4, SCL=GPIO3).");
  }

  prefs.begin("airmouse", false);
  bool haveSavedCal = prefs.getBool("calibrated", false);
  bool forceRecal = (digitalRead(BTN_MIDDLE) == LOW);

  if (haveSavedCal && !forceRecal) {
    gyroYoffset = prefs.getFloat("gyroY", 0);
    gyroZoffset = prefs.getFloat("gyroZ", 0);
    Serial.println("Loaded saved gyro calibration.");
  } else if (mpuReady) {
    Serial.println("Calibrating gyro, keep the device still...");
    if (calibrateGyro()) {
      prefs.putFloat("gyroY", gyroYoffset);
      prefs.putFloat("gyroZ", gyroZoffset);
      prefs.putBool("calibrated", true);
      Serial.println("Calibration done and saved. Won't be needed again unless you hold the middle button at boot.");
    } else {
      Serial.println("Calibration timed out without a stable reading — using zero offset for now.");
    }
  }
  prefs.end();

  setupBle();
}

void handleEscButton() {
  if (updateButton(escBtn)) {
    if (escBtn.stableState) sendKeyReport(0x00, 0x29); // HID Usage ID 0x29 = Keyboard Escape
    else                    sendKeyReport(0x00, 0x00); // Release key
  }
}

void handleClickButtons() {
  bool changed = false;

  if (updateButton(leftBtn)) {
    if (leftBtn.stableState) currentButtonMask |= BTN_LEFT_BIT;
    else                     currentButtonMask &= ~BTN_LEFT_BIT;
    changed = true;
  }

  if (updateButton(rightBtn)) {
    if (rightBtn.stableState) currentButtonMask |= BTN_RIGHT_BIT;
    else                      currentButtonMask &= ~BTN_RIGHT_BIT;
    changed = true;
  }

  if (updateButton(middleBtn)) {
    if (middleBtn.stableState) currentButtonMask |= BTN_MIDDLE_BIT;
    else                       currentButtonMask &= ~BTN_MIDDLE_BIT;
    changed = true;
  }

  if (changed) {
    sendMouseReport(currentButtonMask, 0, 0, 0);
  }
}

void handleScrollButtons() {
  updateButton(scrollUpBtn);
  updateButton(scrollDnBtn);

  unsigned long now = millis();

  if (scrollUpBtn.stableState && (now - lastScrollUpTime > SCROLL_REPEAT_MS)) {
    sendMouseReport(currentButtonMask, 0, 0, 1);
    lastScrollUpTime = now;
  }

  if (scrollDnBtn.stableState && (now - lastScrollDnTime > SCROLL_REPEAT_MS)) {
    sendMouseReport(currentButtonMask, 0, 0, -1);
    lastScrollDnTime = now;
  }
}

/**
 * Read gyro Y/Z axes, apply calibration offset, deadzone, exponential smoothing, and send mouse delta.
 */
void handleMovement() {
  int16_t rawGY, rawGZ;
  if (!readGyroYZ(&rawGY, &rawGZ)) return;

  float gy = (rawGY / 131.0f) - gyroYoffset;
  float gz = (rawGZ / 131.0f) - gyroZoffset;

  float vx = -gz / horizontalDivisor * (invertX ? -1 : 1);
  float vy = -gy / verticalDivisor   * (invertY ? -1 : 1);

  if (fabs(vx) < gyroDeadzone) vx = 0;
  if (fabs(vy) < gyroDeadzone) vy = 0;

  smoothVx = (smoothVx * (1 - smoothFactor)) + (vx * smoothFactor);
  smoothVy = (smoothVy * (1 - smoothFactor)) + (vy * smoothFactor);

  if (fabs(smoothVx) > 0.1f || fabs(smoothVy) > 0.1f) {
    int8_t dx = (int8_t)constrain(smoothVx, -127.0f, 127.0f);
    int8_t dy = (int8_t)constrain(smoothVy, -127.0f, 127.0f);
    sendMouseReport(currentButtonMask, dx, dy, 0);
  }
}

void loop() {
  updateBleLed();

  if (!deviceConnected) {
    delay(50);
    return;
  }

  handleLockButton();

  if (mpuActive) {
    handleMovement();
  }

  handleEscButton();
  handleClickButtons();
  handleScrollButtons();

  delay(8);
}