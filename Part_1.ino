// Filename: Part_1.ino
// Author: Daniel Lee, Shreedhaarini Balamurugan
// Date: May 2026
// Description: Lab 3 Part 1. Reads text from the Arduino Serial Monitor
//              and displays it on a 16x2 I2C LCD using the Wire library.
//              The LiquidCrystal_I2C library is only used for LCD setup.

// ==================== Includes ====================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ==================== Global Objects ====================
// LCD object for address 0x27, 16 columns, and 2 rows.
// Used only for initialization in setup().
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ==================== Macros ====================
// Control bits for the LCD I2C backpack.
#define writeRead 0x00     // RW = 0, so ESP32 writes to LCD
#define enable 0x04        // Enable bit used to latch data into LCD
#define BACKLIGHT 0x08     // Keeps LCD backlight turned on

// ==================== Function Prototypes ====================
void sendData(uint8_t data);
void sendCommand(uint8_t cmd);
void sendNibble(uint8_t nibble, uint8_t regSel);

// ==================== Setup ====================
void setup() {
  Serial.begin(115200);  // Start Serial Monitor communication
  Wire.begin();          // Start I2C communication

  // Initialize LCD using the library, as allowed by the lab skeleton.
  lcd.init();
  lcd.backlight();

  delay(2);              // Short delay to let LCD finish initializing
}

// ==================== Main Loop ====================
void loop() {
  // Only update the LCD when the user enters text in Serial Monitor.
  if (Serial.available() > 0) {

    // Read one full line from Serial Monitor, ending at newline.
    String input = Serial.readStringUntil('\n');

    // Clear the LCD before printing the new message.
    sendCommand(0x01);
    delay(2);

    // Move LCD cursor to the beginning of the first row.
    sendCommand(0x80);

    // Display up to 32 characters total: 16 on row 1 and 16 on row 2.
    for (int i = 0; i < input.length() && i < 32; i++) {

      // After the first 16 characters, move to the beginning of row 2.
      if (i == 16) {
        sendCommand(0x80 | 0x40);
      }

      // Send the current character to the LCD as display data.
      sendData(input[i]);

      // Echo each character to Serial Monitor for debugging.
      Serial.println(input[i]);
    }
  }
}

/*
 * Name: sendData
 * Description: Sends one character byte to the LCD as display data.
 * Parameters:
 *   data - 8-bit ASCII character to display.
 * Returns:
 *   None.
 */
void sendData(uint8_t data) {
  // LCD receives 8-bit data as two 4-bit transfers.
  // RS = 1 tells the LCD this byte is character data.
  sendNibble(data & 0xF0, 0x01);          // Send upper 4 bits first
  sendNibble((data << 4) & 0xF0, 0x01);  // Send lower 4 bits second
}

/*
 * Name: sendCommand
 * Description: Sends one command byte to the LCD.
 * Parameters:
 *   cmd - 8-bit LCD command, such as clear display or set cursor.
 * Returns:
 *   None.
 */
void sendCommand(uint8_t cmd) {
  // LCD commands are also sent as two 4-bit transfers.
  // RS = 0 tells the LCD this byte is a command.
  sendNibble(cmd & 0xF0, 0x00);          // Send upper 4 bits first
  sendNibble((cmd << 4) & 0xF0, 0x00);  // Send lower 4 bits second
}

/*
 * Name: sendNibble
 * Description: Sends a 4-bit LCD value through the I2C backpack.
 * Parameters:
 *   nibble - Upper 4 bits contain the LCD data or command bits.
 *   regSel - Register select bit. 0x00 for command, 0x01 for data.
 * Returns:
 *   None.
 */
void sendNibble(uint8_t nibble, uint8_t regSel) {
  // Send data with Enable HIGH so the LCD can read the nibble.
  Wire.beginTransmission(0x27);
  Wire.write(nibble | BACKLIGHT | enable | writeRead | regSel);
  Wire.endTransmission();

  delayMicroseconds(1);  // Enable pulse must be long enough for LCD timing.

  // Send same data with Enable LOW to latch/process the nibble.
  Wire.beginTransmission(0x27);
  Wire.write(nibble | BACKLIGHT | writeRead | regSel);
  Wire.endTransmission();

  delayMicroseconds(50); // Give LCD time to process the command or data.
}