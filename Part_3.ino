// Filename: Part_3.ino
// Authors: Daniel Lee, Shreedhaarini Balamurugan
// Date: May 2026
// Description: Lab 3 Part 3. Uses interrupts and BLE communication on the ESP32-S3.
//              A timer interrupt updates a counter every second, a button interrupt
//              displays "Button Pressed", and a BLE write callback displays
//              "New Message!" on the LCD.

// ==================== Includes ====================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

// ==================== Global Objects ====================
// LCD object using I2C address 0x27 with 16 columns and 2 rows.
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ==================== Macros ====================
#define BUTTON_PIN 1  

// UUIDs used to identify the BLE service and characteristic.
#define SERVICE_UUID        "12345678-1234-1234-1234-123456789abc"
#define CHARACTERISTIC_UUID "87654321-4321-4321-4321-123456789abc"

// ==================== Global Variables ====================
// Counter is changed inside the timer ISR, so it must be volatile.
volatile int counter = 0;

// Event flags are set by ISRs/callbacks and handled later in loop().
volatile bool timerEvent = false;
volatile bool buttonEvent = false;
volatile bool bleEvent = false;

// Used to pause counter display for 2 seconds after button or BLE event.
volatile bool paused = false;
volatile unsigned long pauseStartTime = 0;

// Hardware timer pointer.
hw_timer_t *timer = NULL;

// ==================== Function Prototypes ====================
void IRAM_ATTR onTimer();
void IRAM_ATTR onButtonPress();

/*
 * Name: onTimer
 * Description: Timer interrupt service routine. Runs once per second.
 *              Increments the counter and sets a flag so loop() can update
 *              the LCD later.
 * Parameters:
 *   None.
 * Returns:
 *   None.
 */
void IRAM_ATTR onTimer() {
  // Do not write to the LCD inside an ISR.
  // Only update shared data and set an event flag.
  if (!paused) {
    counter++;
    timerEvent = true;
  }
}

/*
 * Name: onButtonPress
 * Description: Button interrupt service routine. Sets a flag when the button
 *              is pressed and starts a 2-second pause period.
 * Parameters:
 *   None.
 * Returns:
 *   None.
 */
void IRAM_ATTR onButtonPress() {
  // Keep ISR short: only set flags.
  buttonEvent = true;
  paused = true;

  // Set to 0 so loop() records the actual pause start time safely.
  pauseStartTime = 0;
}

/*
 * Name: MyCallbacks
 * Description: BLE characteristic callback class. When the connected device
 *              writes to the BLE characteristic, the callback sets a flag so
 *              loop() can display a message on the LCD.
 */
class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    // Treat BLE write like an interrupt-style event.
    // LCD updates are handled in loop(), not inside the callback.
    bleEvent = true;
    paused = true;
    pauseStartTime = 0;
  }
};

// ==================== Setup ====================
void setup() {
  // Initialize LCD and show startup message.
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Starting...");

  // Configure button as active-low using the internal pull-up resistor.
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Trigger interrupt when button goes from HIGH to LOW.
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onButtonPress, FALLING);

  // Create hardware timer with 1 MHz clock, giving 1 microsecond resolution.
  timer = timerBegin(1000000);

  // Attach timer ISR.
  timerAttachInterrupt(timer, &onTimer);

  // Trigger timer interrupt every 1,000,000 microseconds, or 1 second.
  timerAlarm(timer, 1000000, true, 0);

  // Initialize BLE device name shown in LightBlue.
  BLEDevice::init("MyESP32");

  // Create BLE server, service, and characteristic.
  BLEServer *pServer = BLEDevice::createServer();
  BLEService *pService = pServer->createService(SERVICE_UUID);

  BLECharacteristic *pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_WRITE
  );

  // Attach callback so a BLE write triggers the bleEvent flag.
  pCharacteristic->setCallbacks(new MyCallbacks());

  // Initial value visible from the BLE app.
  pCharacteristic->setValue("0");

  // Start BLE service and begin advertising.
  pService->start();
  pServer->getAdvertising()->start();
}

// ==================== Main Loop ====================
void loop() {
  // Start the 2-second pause timer after a button or BLE event.
  if (paused && pauseStartTime == 0) {
    pauseStartTime = millis();
  }

  // End the pause after 2 seconds so the counter can resume.
  if (paused && (millis() - pauseStartTime >= 2000)) {
    paused = false;
    pauseStartTime = 0;
  }

  // Handle timer event by displaying the updated counter.
  if (timerEvent && !paused) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Counter: ");
    lcd.print(counter);
    timerEvent = false;
  }

  // Handle button event by displaying button message.
  if (buttonEvent) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Button Pressed");
    buttonEvent = false;
  }

  // Handle BLE write event by displaying BLE message.
  if (bleEvent) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("New Message!");
    bleEvent = false;
  }
}