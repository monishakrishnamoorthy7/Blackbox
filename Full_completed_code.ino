#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <TinyGPSPlus.h>
#include <max6675.h>

// ============================================================
//                    BIKE BLACK BOX
//                    ESP32-S3 PROJECT
// ============================================================
//
// TFT FONT LEVELS:
//
// BIG    = 2x
// MEDIUM = 1.5x
// NORMAL = 1x
//
// BIG:
//   - Page titles
//   - Important values
//   - G-force
//   - Monitoring
//   - Important alerts
//
// MEDIUM:
//   - Status information
//   - READY
//   - Important supporting information
//
// NORMAL:
//   - Labels
//   - Supporting information
//   - GPS coordinates
//
// ============================================================
// DISPLAY:
//
// Landscape
// 160 x 128 pixels
//
// ============================================================



// ============================================================
//                     PIN DEFINITIONS
// ============================================================

// -------------------- TFT --------------------

#define TFT_LED   6
#define TFT_DC    7
#define TFT_CS    10
#define TFT_MOSI  11
#define TFT_SCK   12
#define TFT_RST   14


// -------------------- MPU60500 --------------------

#define MPU_SDA   8
#define MPU_SCL   9
#define MPU_INT   19


// -------------------- MAX6675 --------------------

#define MAX6675_SCK  1
#define MAX6675_CS   2
#define MAX6675_SO   3


// -------------------- BUZZER --------------------

#define BUZZER_PIN 4


// -------------------- PUSH BUTTON --------------------

#define BUTTON_PIN 5


// -------------------- ACS712 --------------------

#define ACS_PIN 13


// -------------------- GPS --------------------
//
// GPS TX -> ESP32 GPIO15
// ESP32 GPIO16 -> GPS RX
//

#define GPS_RX 15
#define GPS_TX 16


// -------------------- A7670C --------------------
//
// A7670C TX -> ESP32 GPIO17
// ESP32 GPIO18 -> A7670C RX
//

#define MODEM_RX 17
#define MODEM_TX 18


// -------------------- VIBRATION --------------------
//
// LOW  = NORMAL
// HIGH = VIBRATION DETECTED
//

#define VIBRATION_PIN 20


// -------------------- MICRO SD --------------------

#define SD_CS   21
#define SD_MISO 39
#define SD_SCK  41
#define SD_MOSI 42


// -------------------- RED LED --------------------

#define RED_LED 38



// ============================================================
//                    SOS PHONE NUMBER
// ============================================================

const char PHONE_NUMBER[] = "+917305804826";



// ============================================================
//                         OBJECTS
// ============================================================

SPIClass tftSPI(HSPI);

Adafruit_ST7735 tft(
  &tftSPI,
  TFT_CS,
  TFT_DC,
  TFT_RST
);


HardwareSerial GPSSerial(2);

TinyGPSPlus gps;


HardwareSerial ModemSerial(1);


MAX6675 thermocouple(
  MAX6675_SCK,
  MAX6675_CS,
  MAX6675_SO
);


SPIClass sdSPI(FSPI);



// ============================================================
//                 MPU60500 REGISTER DEFINITIONS
// ============================================================

#define MPU_ADDR       0x68
#define WHO_AM_I       0x75
#define PWR_MGMT_1     0x6B
#define ACCEL_CONFIG   0x1C
#define ACCEL_XOUT_H   0x3B



// ============================================================
//                         TIMING
// ============================================================

unsigned long lastSensorRead = 0;

unsigned long lastPageChange = 0;

unsigned long countdownStart = 0;

int lastDisplayedSecond = -1;


const unsigned long SENSOR_INTERVAL = 200;

const unsigned long PAGE_INTERVAL = 3000;

const unsigned long COUNTDOWN_TIME = 10000;



// ============================================================
//                    SENSOR VARIABLES
// ============================================================

float ax = 0;

float ay = 0;

float az = 0;

float gForce = 0;

// G-force value captured at the exact moment impact was
// detected. Unlike "gForce" (which keeps updating live every
// SENSOR_INTERVAL), this value is frozen so the countdown
// screen and the SOS SMS always report the actual impact
// reading instead of whatever the sensor reads later.
float triggeredGForce = 0;

float temperature = 0;

float currentAmps = 0;

bool vibrationDetected = false;



// ============================================================
//                       GPS VARIABLES
// ============================================================

double latitude = 0;

double longitude = 0;

bool gpsFix = false;

int gpsSatellites = 0;



// ============================================================
//                      MODEM VARIABLES
// ============================================================

bool networkOK = false;

int signalStrength = 0;



// ============================================================
//                       SD STATUS
// ============================================================

bool sdOK = false;



// ============================================================
//                         TFT PAGES
// ============================================================
//
// 0 = BIKE BLACK BOX
// 1 = MPU60500
// 2 = MAX6675
// 3 = ACS712
// 4 = VIBRATION
// 5 = GPS
// 6 = A7670C
// 7 = SD CARD
//
// ============================================================

int currentPage = 0;



// ============================================================
//                         SOS STATE
// ============================================================

bool accidentCountdown = false;

bool sosSent = false;



// ============================================================
//                    DISPLAY CONSTANTS
// ============================================================
//
// The title is slightly lower than before.
//
// This same position is used for all page titles.
//
// ============================================================

const int TITLE_Y = 7;

const int HEADER_LINE_Y = 34;



// ============================================================
//                    BIG TEXT FUNCTION
// ============================================================
//
// BIG = textSize(2)
//
// Used for important information.
//
// ============================================================

void printBig(
  const char *text,
  int y,
  uint16_t color
) {

  tft.setTextSize(2);

  tft.setTextColor(color);


  int16_t x1;
  int16_t y1;

  uint16_t w;
  uint16_t h;


  tft.getTextBounds(
    text,
    0,
    y,
    &x1,
    &y1,
    &w,
    &h
  );


  int x =
    (160 - w) / 2;


  if (x < 0) {
    x = 0;
  }


  tft.setCursor(
    x,
    y
  );


  tft.print(
    text
  );
}



// ============================================================
//                   NORMAL TEXT FUNCTION
// ============================================================
//
// NORMAL = textSize(1)
//
// ============================================================

void printNormal(
  const char *text,
  int y,
  uint16_t color
) {

  tft.setTextSize(1);

  tft.setTextColor(color);


  int16_t x1;
  int16_t y1;

  uint16_t w;
  uint16_t h;


  tft.getTextBounds(
    text,
    0,
    y,
    &x1,
    &y1,
    &w,
    &h
  );


  int x =
    (160 - w) / 2;


  if (x < 0) {
    x = 0;
  }


  tft.setCursor(
    x,
    y
  );


  tft.print(
    text
  );
}



// ============================================================
//              1.5X MEDIUM TEXT FUNCTION
// ============================================================
//
// Adafruit GFX does not directly provide textSize(1.5).
//
// Therefore a temporary 1x canvas is used and its pixels
// are enlarged by approximately 1.5 times.
//
// ============================================================

void printMedium(
  const char *text,
  int y,
  uint16_t color
) {

  // Temporary canvas
  GFXcanvas1 canvas(
    160,
    16
  );


  // Clear canvas
  canvas.fillScreen(
    0
  );


  // Draw text at normal size
  canvas.setTextSize(1);

  canvas.setTextColor(
    1
  );


  canvas.setCursor(
    0,
    0
  );


  canvas.print(
    text
  );


  // Get original dimensions
  int16_t x1;
  int16_t y1;

  uint16_t w;
  uint16_t h;


  canvas.getTextBounds(
    text,
    0,
    0,
    &x1,
    &y1,
    &w,
    &h
  );


  // 1.5x dimensions
  int scaledWidth =
    (w * 3) / 2;


  // If it cannot fit, use normal size.
  //
  // This prevents any text from wrapping or overflowing.
  //
  if (
    scaledWidth > 158
  ) {

    printNormal(
      text,
      y,
      color
    );

    return;
  }


  // Center the scaled text
  int startX =
    (160 - scaledWidth) / 2;


  // Scale every pixel
  for (
    int sy = 0;
    sy < 8;
    sy++
  ) {

    for (
      int sx = 0;
      sx < w;
      sx++
    ) {

      if (
        canvas.getPixel(
          sx,
          sy
        )
      ) {

        int dx =
          startX +
          (sx * 3) / 2;


        int dy =
          y +
          (sy * 3) / 2;


        // Main pixel
        tft.drawPixel(
          dx,
          dy,
          color
        );


        // Horizontal expansion
        if (
          ((sx * 3) % 2) != 0
        ) {

          tft.drawPixel(
            dx + 1,
            dy,
            color
          );
        }


        // Vertical expansion
        if (
          ((sy * 3) % 2) != 0
        ) {

          tft.drawPixel(
            dx,
            dy + 1,
            color
          );
        }


        // Corner expansion
        if (
          ((sx * 3) % 2) != 0 &&
          ((sy * 3) % 2) != 0
        ) {

          tft.drawPixel(
            dx + 1,
            dy + 1,
            color
          );
        }
      }
    }
  }
}



// ============================================================
//             LARGE BIKE BLACK BOX TITLE
// ============================================================
//
// IMPORTANT:
//
// "BIKE BLACK BOX" at normal textSize(2) is slightly wider
// than the 160-pixel display.
//
// We therefore:
//
//     1. Render it using the BIG size-2 font.
//     2. Compress only its horizontal width slightly.
//
// This keeps the HEIGHT and appearance of a size-2 title,
// while ensuring the entire title stays on one line.
//
// ============================================================

void printMainTitle() {

  // Temporary canvas large enough for size-2 text
  GFXcanvas1 canvas(
    180,
    20
  );


  // Clear canvas
  canvas.fillScreen(
    0
  );


  // BIG font
  canvas.setTextSize(2);

  canvas.setTextColor(
    1
  );


  // Draw title
  canvas.setCursor(
    0,
    0
  );


  canvas.print(
    "BIKE BLACK BOX"
  );


  // Original size
  int16_t x1;
  int16_t y1;

  uint16_t w;
  uint16_t h;


  canvas.getTextBounds(
    "BIKE BLACK BOX",
    0,
    0,
    &x1,
    &y1,
    &w,
    &h
  );


  // Slight horizontal compression.
  //
  // Original size-2 width is approximately 156-168 pixels.
  //
  // Compressing to 88% allows it to fit comfortably.
  //
  int scaledWidth =
    (w * 88) / 100;


  // Center horizontally
  int startX =
    (160 - scaledWidth) / 2;


  if (
    startX < 0
  ) {

    startX = 0;
  }


  // Draw compressed title
  for (
    int sx = 0;
    sx < w;
    sx++
  ) {

    for (
      int sy = 0;
      sy < 16;
      sy++
    ) {

      if (
        canvas.getPixel(
          sx,
          sy
        )
      ) {

        int dx =
          startX +
          (sx * 88) / 100;


        int dy =
          TITLE_Y +
          sy;


        tft.drawPixel(
          dx,
          dy,
          ST77XX_WHITE
        );
      }
    }
  }
}



// ============================================================
//                       DRAW HEADER
// ============================================================
//
// Every sensor title uses:
//
//     TITLE_Y = 7
//
// Separator:
//
//     HEADER_LINE_Y = 34
//
// ============================================================

void drawHeader(
  const char *title
) {

  // Clear display
  tft.fillScreen(
    ST77XX_BLACK
  );


  // BIG title
  printBig(
    title,
    TITLE_Y,
    ST77XX_WHITE
  );


  // Blue separator
  tft.drawLine(
    5,
    HEADER_LINE_Y,
    155,
    HEADER_LINE_Y,
    ST77XX_CYAN
  );
}



// ============================================================
//                      MPU WRITE
// ============================================================

void mpuWrite(
  byte reg,
  byte data
) {

  Wire.beginTransmission(
    MPU_ADDR
  );

  Wire.write(
    reg
  );

  Wire.write(
    data
  );

  Wire.endTransmission();
}



// ============================================================
//                       MPU READ
// ============================================================

void mpuReadBytes(
  byte reg,
  byte count,
  byte *data
) {

  Wire.beginTransmission(
    MPU_ADDR
  );

  Wire.write(
    reg
  );

  Wire.endTransmission(
    false
  );

  Wire.requestFrom(
    MPU_ADDR,
    count
  );


  for (
    byte i = 0;
    i < count;
    i++
  ) {

    if (
      Wire.available()
    ) {

      data[i] =
        Wire.read();
    }
  }
}



// ============================================================
//                   INITIALIZE MPU60500
// ============================================================

bool initMPU() {

  Wire.begin(
    MPU_SDA,
    MPU_SCL
  );


  delay(100);


  // Wake MPU60500
  mpuWrite(
    PWR_MGMT_1,
    0x00
  );


  delay(100);


  // Configure ±8G
  mpuWrite(
    ACCEL_CONFIG,
    0x10
  );


  delay(100);


  // Read WHO_AM_I
  byte who = 0;


  mpuReadBytes(
    WHO_AM_I,
    1,
    &who
  );


  Serial.print(
    "MPU WHO_AM_I: 0x"
  );


  Serial.println(
    who,
    HEX
  );


  return (
    who == 0x68
  );
}



// ============================================================
//                    READ MPU60500
// ============================================================

void readMPU() {

  byte data[6];


  mpuReadBytes(
    ACCEL_XOUT_H,
    6,
    data
  );


  int16_t rawX =
    (data[0] << 8) | data[1];


  int16_t rawY =
    (data[2] << 8) | data[3];


  int16_t rawZ =
    (data[4] << 8) | data[5];


  // ±8G = 4096 LSB/G
  ax =
    (float)rawX / 4096.0;


  ay =
    (float)rawY / 4096.0;


  az =
    (float)rawZ / 4096.0;


  // Calculate total G-force
  gForce =
    sqrt(
      ax * ax +
      ay * ay +
      az * az
    );
}



// ============================================================
//                         READ GPS
// ============================================================

void readGPS() {

  // Process GPS data
  while (
    GPSSerial.available()
  ) {

    gps.encode(
      GPSSerial.read()
    );
  }


  // Check recent GPS fix
  if (
    gps.location.isValid() &&
    gps.location.age() < 5000
  ) {

    gpsFix = true;


    latitude =
      gps.location.lat();


    longitude =
      gps.location.lng();

  } else {

    gpsFix = false;
  }


  // Satellites
  if (
    gps.satellites.isValid()
  ) {

    gpsSatellites =
      gps.satellites.value();

  } else {

    gpsSatellites = 0;
  }
}



// ============================================================
//                         READ ACS712
// ============================================================

void readCurrent() {

  int raw =
    analogRead(
      ACS_PIN
    );


  float sensorVoltage =
    ((float)raw / 4095.0) * 3.3;


  float actualVoltage =
    sensorVoltage * 2.0;


  // ACS712 30A
  currentAmps =
    (actualVoltage - 2.5) / 0.066;


  // Display magnitude
  if (
    currentAmps < 0
  ) {

    currentAmps =
      -currentAmps;
  }
}



// ============================================================
//                    READ VIBRATION SENSOR
// ============================================================
//
// LOW  = NORMAL
// HIGH = VIBRATION DETECTED
//
// ============================================================

void readVibration() {

  vibrationDetected =
    (
      digitalRead(
        VIBRATION_PIN
      ) == HIGH
    );
}



// ============================================================
//                    READ TEMPERATURE
// ============================================================

void readTemperature() {

  temperature =
    thermocouple.readCelsius();
}



// ============================================================
//                       CHECK MODEM
// ============================================================

void checkModem() {

  ModemSerial.println(
    "AT+CSQ"
  );


  delay(300);


  String response = "";


  while (
    ModemSerial.available()
  ) {

    response +=
      ModemSerial.readString();
  }


  Serial.println(
    response
  );


  int index =
    response.indexOf(
      "+CSQ:"
    );


  if (
    index >= 0
  ) {

    int comma =
      response.indexOf(
        ',',
        index
      );


    if (
      comma > index
    ) {

      String value =
        response.substring(
          index + 5,
          comma
        );


      signalStrength =
        value.toInt();
    }
  }


  // Network registration
  ModemSerial.println(
    "AT+CREG?"
  );


  delay(300);


  response = "";


  while (
    ModemSerial.available()
  ) {

    response +=
      ModemSerial.readString();
  }


  Serial.println(
    response
  );


  if (
    response.indexOf(",1") >= 0 ||
    response.indexOf(",5") >= 0
  ) {

    networkOK = true;

  } else {

    networkOK = false;
  }
}



// ============================================================
//                    BIKE BLACK BOX PAGE
// ============================================================
//
// THIS IS THE ONLY PAGE CHANGED IN THIS VERSION.
//
// TITLE:
//     BIG / 2
//
// ALL SYSTEMS OK:
//     NORMAL / 1
//
// MONITORING:
//     MEDIUM / 1.5
//
// READY:
//     MEDIUM / 1.5
//
// ============================================================

void showSystemPage() {

  // Clear screen
  tft.fillScreen(
    ST77XX_BLACK
  );


  // ----------------------------------------------------------
  // BIKE BLACK BOX
  // ----------------------------------------------------------
  //
  // BIG TITLE
  //
  // Horizontally compressed only enough to fit.
  //
  printMainTitle();


  // Blue separator
  tft.drawLine(
    5,
    HEADER_LINE_Y,
    155,
    HEADER_LINE_Y,
    ST77XX_CYAN
  );


  // ----------------------------------------------------------
  // ALL SYSTEMS OK
  // ----------------------------------------------------------
  //
  // NORMAL = SIZE 1
  //
  printNormal(
    "ALL SYSTEMS OK",
    50,
    ST77XX_GREEN
  );


  // ----------------------------------------------------------
  // MONITORING
  // ----------------------------------------------------------
  //
  // MEDIUM = SIZE 1.5
  //
  printMedium(
    "MONITORING",
    72,
    ST77XX_GREEN
  );


  // ----------------------------------------------------------
  // READY
  // ----------------------------------------------------------
  //
  // MEDIUM = SIZE 1.5
  //
  printMedium(
    "READY",
    101,
    ST77XX_WHITE
  );
}



// ============================================================
//                         MPU PAGE
// ============================================================

void showMPUPage() {

  drawHeader(
    "MPU60500"
  );


  // Label
  printNormal(
    "G-FORCE",
    46,
    ST77XX_CYAN
  );


  // G-force
  char text[20];


  sprintf(
    text,
    "%.2f G",
    gForce
  );


  // Important value = BIG
  printBig(
    text,
    62,
    ST77XX_WHITE
  );


  // Status
  if (
    gForce >= 2.5
  ) {

    printBig(
      "IMPACT",
      95,
      ST77XX_RED
    );

  } else {

    printMedium(
      "STATUS NORMAL",
      96,
      ST77XX_GREEN
    );
  }
}



// ============================================================
//                      MAX6675 PAGE
// ============================================================

void showMAXPage() {

  drawHeader(
    "MAX6675"
  );


  // Label
  printNormal(
    "TEMPERATURE",
    46,
    ST77XX_CYAN
  );


  // Temperature
  char text[20];


  sprintf(
    text,
    "%.1f C",
    temperature
  );


  // Important value = BIG
  printBig(
    text,
    62,
    ST77XX_WHITE
  );


  // Temperature status
  if (
    temperature > 100
  ) {

    printBig(
      "WARNING",
      95,
      ST77XX_RED
    );

  } else {

    printMedium(
      "STATUS NORMAL",
      96,
      ST77XX_GREEN
    );
  }
}



// ============================================================
//                       ACS712 PAGE
// ============================================================

void showACSPage() {

  drawHeader(
    "ACS712"
  );


  // Label
  printNormal(
    "CURRENT",
    46,
    ST77XX_CYAN
  );


  // Current value
  char text[20];


  sprintf(
    text,
    "%.2f A",
    currentAmps
  );


  // Important value = BIG
  printBig(
    text,
    62,
    ST77XX_WHITE
  );


  // Status
  printMedium(
    "STATUS NORMAL",
    96,
    ST77XX_GREEN
  );
}



// ============================================================
//                    VIBRATION PAGE
// ============================================================

void showVibrationPage() {

  drawHeader(
    "VIBRATION"
  );


  // Label
  printNormal(
    "SENSOR STATUS",
    46,
    ST77XX_CYAN
  );


  if (
    vibrationDetected
  ) {

    // Important state
    printBig(
      "DETECTED",
      62,
      ST77XX_RED
    );


    printNormal(
      "VIBRATION ACTIVE",
      96,
      ST77XX_RED
    );

  } else {

    // Important state
    printBig(
      "NORMAL",
      62,
      ST77XX_GREEN
    );


    printNormal(
      "NO VIBRATION",
      96,
      ST77XX_GREEN
    );
  }
}



// ============================================================
//                         GPS PAGE
// ============================================================

void showGPSPage() {

  drawHeader(
    "GPS"
  );


  if (
    gpsFix
  ) {

    // Important state
    printBig(
      "FIX YES",
      42,
      ST77XX_GREEN
    );


    // Satellites
    char satText[30];


    sprintf(
      satText,
      "SAT %d",
      gpsSatellites
    );


    printNormal(
      satText,
      68,
      ST77XX_CYAN
    );


    // Latitude
    char latText[30];


    sprintf(
      latText,
      "LAT %.5f",
      latitude
    );


    printNormal(
      latText,
      86,
      ST77XX_WHITE
    );


    // Longitude
    char lonText[30];


    sprintf(
      lonText,
      "LON %.5f",
      longitude
    );


    printNormal(
      lonText,
      104,
      ST77XX_WHITE
    );

  } else {

    // No fix
    printBig(
      "NO FIX",
      55,
      ST77XX_YELLOW
    );


    printNormal(
      "WAITING FOR GPS",
      85,
      ST77XX_YELLOW
    );
  }
}



// ============================================================
//                       A7670C PAGE
// ============================================================

void showModemPage() {

  drawHeader(
    "A7670C"
  );


  // Network
  if (
    networkOK
  ) {

    printMedium(
      "4G CONNECTED",
      43,
      ST77XX_GREEN
    );

  } else {

    printMedium(
      "4G WAITING",
      43,
      ST77XX_YELLOW
    );
  }


  // Signal
  char signalText[30];


  sprintf(
    signalText,
    "SIGNAL %d",
    signalStrength
  );


  printNormal(
    signalText,
    66,
    ST77XX_CYAN
  );


  // SMS
  printNormal(
    "SMS READY",
    84,
    ST77XX_GREEN
  );


  // Call
  printNormal(
    "CALL READY",
    102,
    ST77XX_GREEN
  );
}



// ============================================================
//                         SD PAGE
// ============================================================

void showSDPage() {

  drawHeader(
    "SD CARD"
  );


  if (
    sdOK
  ) {

    printMedium(
      "STATUS READY",
      52,
      ST77XX_GREEN
    );


    printNormal(
      "LOGGING ACTIVE",
      80,
      ST77XX_GREEN
    );

  } else {

    printMedium(
      "CHECK",
      52,
      ST77XX_YELLOW
    );


    printNormal(
      "CARD NOT INITIALIZED",
      80,
      ST77XX_YELLOW
    );
  }
}



// ============================================================
//                       SHOW NORMAL PAGE
// ============================================================

void showPage() {

  switch (
    currentPage
  ) {

    case 0:

      showSystemPage();

      break;


    case 1:

      showMPUPage();

      break;


    case 2:

      showMAXPage();

      break;


    case 3:

      showACSPage();

      break;


    case 4:

      showVibrationPage();

      break;


    case 5:

      showGPSPage();

      break;


    case 6:

      showModemPage();

      break;


    case 7:

      showSDPage();

      break;
  }
}



// ============================================================
//                     SOS STATUS SCREEN
// ============================================================
//
// SOS ACTIVE  = BIG / SIZE 2
//
// GPS status = NORMAL / SIZE 1
//
// SENDING SMS...
// SMS SENT
// CALLING...
// CALL ACTIVE
// SOS COMPLETE
//
// All SOS progress/status messages are MEDIUM / SIZE 1.5
//
// ============================================================

void showSOSStatus(
  const char *status,
  uint16_t statusColor
) {

  // Clear screen
  tft.fillScreen(
    ST77XX_BLACK
  );


  // ----------------------------------------------------------
  // SOS TITLE
  // ----------------------------------------------------------
  //
  // KEEP BIG
  //
  printBig(
    "SOS ACTIVE",
    TITLE_Y,
    ST77XX_RED
  );


  // ----------------------------------------------------------
  // RED SEPARATOR
  // ----------------------------------------------------------

  tft.drawLine(
    5,
    HEADER_LINE_Y,
    155,
    HEADER_LINE_Y,
    ST77XX_RED
  );


  // ----------------------------------------------------------
  // GPS STATUS
  // ----------------------------------------------------------
  //
  // KEEP NORMAL
  //
  if (
    gpsFix
  ) {

    printNormal(
      "GPS: FIXED",
      45,
      ST77XX_GREEN
    );

  } else {

    printNormal(
      "GPS: NO FIX",
      45,
      ST77XX_YELLOW
    );
  }


  // ----------------------------------------------------------
  // SOS PROGRESS STATUS
  // ----------------------------------------------------------
  //
  // CHANGED FROM BIG TO MEDIUM 1.5
  //
  // This applies to:
  //
  // SENDING SMS...
  // SMS SENT
  // CALLING...
  // CALL ACTIVE
  // SOS COMPLETE
  //
  // The text remains centered and will not wrap.
  //
  printMedium(
    status,
    63,
    statusColor
  );


  // ----------------------------------------------------------
  // GPS COORDINATES
  // ----------------------------------------------------------
  //
  // KEEP NORMAL
  //
  if (
    gpsFix
  ) {

    char latText[30];


    sprintf(
      latText,
      "LAT %.5f",
      latitude
    );


    printNormal(
      latText,
      94,
      ST77XX_WHITE
    );


    char lonText[30];


    sprintf(
      lonText,
      "LON %.5f",
      longitude
    );


    printNormal(
      lonText,
      110,
      ST77XX_WHITE
    );
  }
}

// ============================================================
//                    SOS COUNTDOWN SCREEN
// ============================================================

void showSOSCountdown() {

  unsigned long elapsed =
    millis() - countdownStart;


  // Safe remaining calculation
  unsigned long remaining =
    (
      elapsed >= COUNTDOWN_TIME
    )
    ? 0
    : COUNTDOWN_TIME - elapsed;


  int remainingSeconds =
    (remaining + 999) / 1000;


  if (
    remainingSeconds < 0
  ) {

    remainingSeconds = 0;
  }


  // Clear display
  tft.fillScreen(
    ST77XX_BLACK
  );


  // Impact title
  printBig(
    "!! IMPACT !!",
    TITLE_Y,
    ST77XX_RED
  );


  // Separator
  tft.drawLine(
    5,
    HEADER_LINE_Y,
    155,
    HEADER_LINE_Y,
    ST77XX_RED
  );


  // G-force
  //
  // Uses the frozen impact value, not the live "gForce",
  // so it keeps showing the reading that triggered the SOS
  // instead of resetting back to a normal value on screen.
  char gText[20];


  sprintf(
    gText,
    "%.2f G",
    triggeredGForce
  );


  printBig(
    gText,
    52,
    ST77XX_WHITE
  );


  // Countdown
  char countdownText[30];


  sprintf(
    countdownText,
    "SOS IN %d SEC",
    remainingSeconds
  );


  printNormal(
    countdownText,
    78,
    ST77XX_YELLOW
  );


  // Cancel instruction
  printNormal(
    "PRESS BUTTON TO",
    98,
    ST77XX_CYAN
  );


  printNormal(
    "CANCEL",
    112,
    ST77XX_CYAN
  );
}



// ============================================================
//                         SEND SOS SMS
// ============================================================
//
// SMS contains:
//
//     BIKE BLACK BOX SOS ALERT!
//     Impact detected: X.XX G
//     Location: Google Maps link
//
// ============================================================

void sendSOS() {

  // Get latest GPS data
  readGPS();


  // Show SMS sending
  showSOSStatus(
    "SENDING SMS...",
    ST77XX_YELLOW
  );


  // Create SMS
  String message =
    "BIKE BLACK BOX SOS ALERT!\n";


  // Add G-force
  //
  // Uses the frozen impact value ("triggeredGForce"), not the
  // live "gForce" — by the time the SMS actually sends (after
  // the 10 second countdown), the live reading has already
  // settled back to normal.
  char gText[30];


  sprintf(
    gText,
    "Impact detected: %.2f G\n",
    triggeredGForce
  );


  message +=
    gText;


  // ----------------------------------------------------------
  // GPS LOCATION LINK
  // ----------------------------------------------------------

  if (
    gpsFix
  ) {

    char location[150];


    // Google Maps link
    sprintf(
      location,
      "Location: https://maps.google.com/?q=%.6f,%.6f",
      latitude,
      longitude
    );


    message +=
      location;

  } else {

    message +=
      "GPS: LOCATION NOT AVAILABLE";
  }


  message +=
    "\nSOS activated after 10 sec.";


  // Serial output
  Serial.println(
    "========== SOS SMS =========="
  );


  Serial.println(
    message
  );


  // SMS text mode
  ModemSerial.println(
    "AT+CMGF=1"
  );


  delay(500);


  // Recipient
  ModemSerial.print(
    "AT+CMGS=\""
  );


  ModemSerial.print(
    PHONE_NUMBER
  );


  ModemSerial.println(
    "\""
  );


  delay(1000);


  // Send SMS
  ModemSerial.print(
    message
  );


  // CTRL+Z
  ModemSerial.write(
    26
  );


  // Wait for SMS
  delay(5000);


  // SMS sent
  showSOSStatus(
    "SMS SENT",
    ST77XX_GREEN
  );


  delay(1500);
}



// ============================================================
//                         MAKE CALL
// ============================================================

void makeCall() {

  // Show calling
  showSOSStatus(
    "CALLING...",
    ST77XX_YELLOW
  );


  // Dial number
  ModemSerial.print(
    "ATD"
  );


  ModemSerial.print(
    PHONE_NUMBER
  );


  ModemSerial.println(
    ";"
  );


  // Wait
  delay(2000);


  // Call active
  showSOSStatus(
    "CALL ACTIVE",
    ST77XX_GREEN
  );


  // Keep call active
  delay(10000);


  // Hang up
  ModemSerial.println(
    "ATH"
  );


  delay(1000);


  // SOS complete
  showSOSStatus(
    "SOS COMPLETE",
    ST77XX_GREEN
  );


  delay(2000);
}



// ============================================================
//                         CANCEL SOS
// ============================================================

void cancelSOS() {

  // Stop countdown
  accidentCountdown =
    false;


  // Reset SOS
  sosSent =
    false;


  // Buzzer OFF
  digitalWrite(
    BUZZER_PIN,
    LOW
  );


  // Red LED OFF
  digitalWrite(
    RED_LED,
    LOW
  );


  Serial.println(
    "SOS CANCELLED"
  );
}



// ============================================================
//                       TRIGGER SOS
// ============================================================

void triggerSOS() {

  // Freeze the G-force reading at the moment of impact.
  //
  // "gForce" keeps changing every SENSOR_INTERVAL, so it must
  // be captured here, once, before it drifts back to normal.
  triggeredGForce =
    gForce;


  // Start countdown
  accidentCountdown =
    true;


  // Save start time
  countdownStart =
    millis();


  // Force refresh
  lastDisplayedSecond =
    -1;


  // SOS not sent
  sosSent =
    false;


  // Red LED ON
  digitalWrite(
    RED_LED,
    HIGH
  );


  // Buzzer ON
  digitalWrite(
    BUZZER_PIN,
    HIGH
  );


  // Immediately show impact
  showSOSCountdown();
}



// ============================================================
//                    HANDLE SOS COUNTDOWN
// ============================================================

void handleCountdown() {

  // Nothing to do if countdown inactive
  if (
    !accidentCountdown
  ) {

    return;
  }


  // Elapsed time
  unsigned long elapsed =
    millis() - countdownStart;


  // Keep GPS updated
  readGPS();


  // ----------------------------------------------------------
  // CANCEL BUTTON
  // ----------------------------------------------------------

  if (
    digitalRead(
      BUTTON_PIN
    ) == LOW
  ) {

    // Cancel
    cancelSOS();


    // Return to main page
    currentPage =
      0;


    showPage();


    // Restart page timer
    lastPageChange =
      millis();


    // Reset countdown state
    lastDisplayedSecond =
      -1;


    // Button debounce
    delay(300);


    return;
  }


  // ----------------------------------------------------------
  // COUNTDOWN DISPLAY
  // ----------------------------------------------------------

  int currentSecond =
    elapsed / 1000;


  if (
    currentSecond !=
    lastDisplayedSecond
  ) {

    lastDisplayedSecond =
      currentSecond;


    showSOSCountdown();
  }


  // ----------------------------------------------------------
  // COUNTDOWN FINISHED
  // ----------------------------------------------------------

  if (
    elapsed >= COUNTDOWN_TIME &&
    !sosSent
  ) {

    // Buzzer OFF
    digitalWrite(
      BUZZER_PIN,
      LOW
    );


    // Latest GPS
    readGPS();


    // Send SMS
    sendSOS();


    // Make call
    makeCall();


    // Mark SOS complete
    sosSent =
      true;


    // Stop countdown
    accidentCountdown =
      false;


    // Red LED OFF
    digitalWrite(
      RED_LED,
      LOW
    );


    // Return to main page
    currentPage =
      0;


    showPage();


    // Restart page timer
    lastPageChange =
      millis();


    // Reset countdown state
    lastDisplayedSecond =
      -1;
  }
}



// ============================================================
//                            SETUP
// ============================================================

void setup() {

  // ==========================================================
  // SERIAL MONITOR
  // ==========================================================

  Serial.begin(
    115200
  );


  delay(1000);



  // ==========================================================
  // GPIO SETUP
  // ==========================================================

  // TFT backlight
  pinMode(
    TFT_LED,
    OUTPUT
  );


  digitalWrite(
    TFT_LED,
    HIGH
  );


  // Buzzer
  pinMode(
    BUZZER_PIN,
    OUTPUT
  );


  digitalWrite(
    BUZZER_PIN,
    LOW
  );


  // Button
  pinMode(
    BUTTON_PIN,
    INPUT_PULLUP
  );


  // Vibration
  pinMode(
    VIBRATION_PIN,
    INPUT
  );


  // Red LED
  pinMode(
    RED_LED,
    OUTPUT
  );


  digitalWrite(
    RED_LED,
    LOW
  );


  // ACS712
  pinMode(
    ACS_PIN,
    INPUT
  );



  // ==========================================================
  // TFT SETUP
  // ==========================================================

  tftSPI.begin(
    TFT_SCK,
    -1,
    TFT_MOSI,
    TFT_CS
  );


  tft.initR(
    INITR_BLACKTAB
  );


  // Landscape
  //
  // 160 x 128
  //
  tft.setRotation(
    1
  );


  // Clear
  tft.fillScreen(
    ST77XX_BLACK
  );



  // ==========================================================
  // MPU60500 SETUP
  // ==========================================================

  bool mpuOK =
    initMPU();


  Serial.print(
    "MPU STATUS: "
  );


  if (
    mpuOK
  ) {

    Serial.println(
      "OK"
    );

  } else {

    Serial.println(
      "FAILED"
    );
  }



  // ==========================================================
  // GPS SETUP
  // ==========================================================

  // GPS TX -> GPIO15
  // GPIO16 -> GPS RX
  //
  GPSSerial.begin(
    9600,
    SERIAL_8N1,
    GPS_RX,
    GPS_TX
  );



  // ==========================================================
  // A7670C SETUP
  // ==========================================================

  // A7670C TX -> GPIO17
  // GPIO18 -> A7670C RX
  //
  ModemSerial.begin(
    115200,
    SERIAL_8N1,
    MODEM_RX,
    MODEM_TX
  );


  delay(1000);


  // Test modem
  ModemSerial.println(
    "AT"
  );


  delay(500);



  // ==========================================================
  // INITIAL SENSOR READ
  // ==========================================================

  readMPU();

  readGPS();

  readCurrent();

  readVibration();

  readTemperature();



  // ==========================================================
  // SD CARD
  // ==========================================================
  //
  // Filesystem initialization remains disabled.
  //
  // Raw SPI testing previously confirmed hardware response.
  //
  // ==========================================================

  sdOK =
    false;



  // ==========================================================
  // FIRST PAGE
  // ==========================================================

  currentPage =
    0;


  showPage();


  lastPageChange =
    millis();



  // ==========================================================
  // SERIAL READY MESSAGE
  // ==========================================================

  Serial.println(
    "================================"
  );


  Serial.println(
    "       BIKE BLACK BOX READY"
  );


  Serial.println(
    "================================"
  );
}



// ============================================================
//                            LOOP
// ============================================================

void loop() {

  // Current time
  unsigned long now =
    millis();


  // ==========================================================
  // SENSOR READING
  // ==========================================================

  if (
    now - lastSensorRead >=
    SENSOR_INTERVAL
  ) {

    lastSensorRead =
      now;


    // MPU60500
    readMPU();


    // GPS
    readGPS();


    // ACS712
    readCurrent();


    // Vibration
    readVibration();


    // MAX6675
    readTemperature();
  }



  // ==========================================================
  // SOS HANDLER
  // ==========================================================

  handleCountdown();



  // ==========================================================
  // IMPACT DETECTION
  // ==========================================================
  //
  // TEST CONDITION:
  //
  //     G-force >= 2.5 G
  //
  // ==========================================================

  if (
    gForce >= 2.5 &&
    !accidentCountdown &&
    !sosSent
  ) {

    triggerSOS();
  }



  // ==========================================================
  // NORMAL PAGE ROTATION
  // ==========================================================
  //
  // Pages change every 3 seconds.
  //
  // During SOS countdown the normal page rotation stops.
  //
  // ==========================================================

  if (
    !accidentCountdown &&
    now - lastPageChange >=
    PAGE_INTERVAL
  ) {

    lastPageChange =
      now;


    currentPage++;


    if (
      currentPage > 7
    ) {

      currentPage = 0;
    }


    showPage();
  }
}