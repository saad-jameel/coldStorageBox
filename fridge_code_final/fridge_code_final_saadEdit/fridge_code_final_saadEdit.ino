// this code was written by Engr.Abdullah abid , Engr.aabid721@gmail.com; +92 300 4174 288 //
// Further Edition Saad Jameel //
// Embedd new temp, current sensors // 
// New Data to cloud and LCD // 
// Further information contact on the given email and no //
// Saad Jameel, sjameel.rime21smme@student.nust.edu.pk //



// Libraries
#include <LiquidCrystal_I2C.h>  // LCD
#include <Wire.h>
#include <WiFi.h>               // wifi cumunication
#include <WiFiClientSecure.h>   // google sheet Upload
#include <DHT.h>                // Humidity and tempreature sensors
#include <Adafruit_Sensor.h>    // multiple sensors
#include <BH1750.h>             // light sensor
#include <RTClib.h>             // Real Time clock module
#include "FS.h"                 // SD card module
#include "SD.h"                 // SD card module
#include <SPI.h>                // SD card module
#include <Adafruit_INA219.h>    // Current sensors
#include <ezButton.h>           // Buttons Encoder/PushButton
#include <Preferences.h>        // Permanent Memory ESP32
#include <HTTPClient.h>         // cloud (thingspeak) to read/write to mobile app
#include <ArduinoJson.h>        // pares out desired integers from cloud.
#include <OneWire.h>            // For Thermocouple (oneWire protocol)
#include <DallasTemperature.h>  // For Thermocouple (Temp Measurements)


// Wifi Connection
const char *ssid = "TP-Link_11EB";     // SSID (name) of your WiFi network
const char *password = "Pakistan123";  // Password for your WiFi network

// const char *ssid = "Local";              // SSID (name) of your WiFi network
// const char *password = "secret123";      // Password for your WiFi network
const char *host = "script.google.com";  // Hostname or address of the server you're connecting to ( google in this case )
const int httpsPort = 443;               // Port number for HTTPS connections, which is typically 443

// Google Cloud Address
WiFiClientSecure client;  // Create an instance of the WiFiClientSecure class to enable HTTPS (SSL/TLS) connections
// String GAS_ID = "AKfycbyoyLhaer2iOFpYTuy9nTCOqTpDxKHRuFS5DBlC6wPpmJSD-EJNDv3q21MpMqMW790r";  // Google Apps Script (GAS) deployment ID for accessing your script
String GAS_ID = "AKfycbxHIvR9OK8px927vt3F_XAiS_zrr8STqlq41-Yfqxhi-EO0rTcuexr67bkKYh7gqWU4";


// Thingspeak varibles:
const char *writeApiKey = "3GFH18KFVX9EPQ2Y";  // Write API Key for sending data to a ThingSpeak channel
const char *readApiKey = "CKCK71RRDQ6CS1GH";   // Read API Key for retrieving data from a ThingSpeak channel
const char *server = "api.thingspeak.com";     // Address of the ThingSpeak API server

// Define the I2C addresses Sensors etc
#define DS3231_ADDRESS 0x68        // DS3231 RTC
#define EEPROM_ADDRESS 0x57        // EEPROM ESP - NonVolatile/Permanenet Memory
#define BH1750_ADDRESS 0x23        // BH1750 LightSensor
Adafruit_INA219 Solar_Curr(0x41);  // INA-219 CurrentSensor, A0 (see module) is jumpered.
// Adafruit_INA219 Battery_Curr(0x44);  // INA-219 CurrentSensor, A1 is Jumpered.    // this sensor is removed
Adafruit_INA219 Fridge_Curr(0x40);  // INA-219 CurrentSensor, None is jumpered.

// Define Pins
#define ON_Board_LED 2  // Used for device status
#define SD_CS 5         // Chip Select (CS) pin for the SD card module, used in SPI communication
#define RELAY_PIN_1 25  // Control Pin for SolarPannel
#define RELAY_PIN_2 26  // Control pin for Refrigerator
#define RELAY_PIN_3 27  // Control pin for Humidifier

#define CURR_COMP1 2   // Compressor 1 Current Sensor
#define CURR_COMP2 12  // Compressor 2 Current Sensor
#define CURR_COMP3 15  // Compressor 3 Current Sensor
#define CURR_COMP4 39  // Compressor 4 Current Sensor

// Current Sensor Parameters
#define COMPENSATION_FACTOR_H 1
#define COMPENSATION_FACTOR_L 1.105
#define NO_SAMPLE 50

#define TEMP_SENSOR_BUS 4  // All temp sensors are terminated on Pin4

/* 
  Encoder Definitions:
   Pins are used for the encoder:
   Which is the Knob we press and rotate
   to control the tempreature and humidity manually
*/
bool encoder_Update = false;  // True if Encoder Changes Manually
#define CLK_PIN 17            // clockPin -> detect rotation
#define DT_PIN 16             // DataPin  -> determine rotation & direction
#define SW_PIN 0              // SwitchPin -> knob pressing

#define scroll_button 14  // Indipendent pshButn -> Scroll Values on LCD

int solar_trigger = 28;  // Overcharge Protection -> Turn off Solar When Battery is 29V

// Resistor values for voltage dividers
#define R1_S 56000.0
#define R2_S 1000.0
#define R1_B 10000.0
#define R2_B 990.0
#define R1_F 10000.0
#define R2_F 990.0
const float vRef = 3.3;  // the voltage refrence of the Esp32

// Define Sensors
DHT dht1(32, DHT22);                       // Temp&Humid Sensor DHT22
DHT dht2(33, DHT22);                       // Temp&Humid Sensor DHT22
RTC_DS3231 rtc;                            // Define RTC
BH1750 lightMeter(BH1750_ADDRESS);         // Define LightSensor BH1750
OneWire oneWire(TEMP_SENSOR_BUS);          // OneWire Protocol for TempBUS
DallasTemperature thermoCouple(&oneWire);  // Setup Temp Sensors on ONEWIRE


// function to print a ThermoCouple addresses
void printAddress(DeviceAddress deviceAddress) {
  for (uint8_t i = 0; i < 8; i++) {
    if (deviceAddress[i] < 16) Serial.print("0");
    Serial.print(deviceAddress[i], HEX);
  }
}

// Global Variables for Termocouple
int numberOfDevices;              // No. of thermocouple terminated on pin4
DeviceAddress tempDeviceAddress;  // To store the Thermocouple Address {each have one unique Address}
/* 
  Function reads the OneWire 
  Reads all the devices and its temperature
  A pointer function is used to return an array of all temps
*/
float *getPlatesTemperatures() {
  static float temperatures[5];        // Max no. of Thermocouple Attached
  thermoCouple.requestTemperatures();  // get temperatures (using dallasTemp Lib)

  // Loop through each device, get temperature data
  for (int i = 0; i < numberOfDevices; i++) {
    if (thermoCouple.getAddress(tempDeviceAddress, i)) {
      float tempC = thermoCouple.getTempC(tempDeviceAddress);
      temperatures[i] = tempC;
    } else {
      temperatures[i] = NAN;  // If no device address found, return NAN
    }
  }

  return temperatures;
}


//Function to read current using a shunt(1.5m OHM) and INA219
float readCurrent(Adafruit_INA219 &sensor, const char* sensorName) {
  float shuntVoltage_mV = sensor.getShuntVoltage_mV();  // Get shunt voltage in millivolts
  Serial.print(sensorName);
  Serial.println(shuntVoltage_mV);
  float current_A = shuntVoltage_mV / 0.6818;              // Calculate current based on your specific requirement
  return current_A;                                     // Return current in Amps
}

// Function to read voltage using a voltage divider
float readVoltage(int analogPin, float R1, float R2) {
  int sensorValue = analogRead(analogPin);                   // Read the analog value
  float measuredVoltage = (sensorValue * vRef) / 4095.0;     // Convert to voltage
  float actualVoltage = measuredVoltage * ((R1 + R2) / R2);  // Calculate actual voltage using voltage divider formula
  return actualVoltage;
}

/*
  This function calculates the current for each compressor
  Calculation is same as VDR but with compensation for sensor noice
  Linear formulation for voltage to current is derived
*/
// Right now, we do not have any pins left on ESP322 that is why we are not using these
// float comp_curr(int SENSOR_PIN) {
//   float voltage = 0;
//   long sum = 0;
//   Serial.print("Seonsr: ");
//   Serial.print(SENSOR_PIN);
//   for (int i = 0; i < NO_SAMPLE; i++) {
//     sum += analogRead(SENSOR_PIN);
//     delay(1);
//   }
//   int analogValue = sum / NO_SAMPLE;  // Avg out all current
//   Serial.print(" ANALOG VALUE: ");
//   Serial.print(analogValue);

//   if (analogValue < 4095 / 2) {
//     voltage = (analogValue / 4095.0) * 3.3 * COMPENSATION_FACTOR_L;  // Convert ADC value to voltage (3.3V reference)
//   } else {
//     voltage = (analogValue / 4095.0) * 3.3 * COMPENSATION_FACTOR_H;  // Convert ADC value to voltage (3.3V reference)
//   }


//   // Current equation based on sensor characteristics
//   float current = (voltage - 1.69) / 0.33;  //  2 * (voltage - 2.4);  // I = 2 * (V - 2.4)
//   Serial.print(" VOLT: ");
//   Serial.print(voltage);
//   Serial.print(" CUR: ");
//   Serial.println(current);
//   return voltage;
// }

volatile int select_button = 0;  // If EncoderButton is presssed

int set_humi_val = 0;  // Desired Humidity
int set_temp_val = 0;  // Desired Temeperature

int CLK_state;       // Encoder Clock Direction
int prev_CLK_state;  // Previous Encoder Clock Direction

int scroll_val = 0;  // PageNo of LCD

ezButton button(SW_PIN);             // EncoderButton
ezButton scroll(scroll_button);      // PushButton for Scrolling
Preferences preferences;             // Lib used to store values in permanent Memory of ESP32
LiquidCrystal_I2C lcd(0x27, 20, 4);  // InitLCD  (4x20) adress ->0x27


// Function for Setting Temp&Hmid Setpoint via Encoders
void setting_setpoints() {
  bool valueChanged = false;  // Flag -> Ture if setpoint changes
  if (select_button == 1) {   // Humidity adjustment
    if (CLK_state != prev_CLK_state && CLK_state == HIGH) {
      if (digitalRead(DT_PIN) == HIGH) {
        // Increase humidity setpoint if within upper limit
        if (set_humi_val < 100) {  // Check upper limit
          set_humi_val++;          // Increase value
          valueChanged = true;
          encoder_Update = true;  // Flag that the encoder was updated
        }
      } else {                   // Decrease humidity setpoint if above lower limit
        if (set_humi_val > 0) {  // Check lower limit
          set_humi_val--;        // Decrease Value
          valueChanged = true;
          encoder_Update = true;  // Flag that the encoder was updated
        }
      }
      if (valueChanged) {
        // Update the display and serial output if the humidity value changed
        lcd.setCursor(0, 0);
        lcd.print("Humid");
        lcd.setCursor(6, 0);
        lcd.print("    ");  // Clear previous value
        lcd.setCursor(6, 0);
        lcd.print(set_humi_val);
        Serial.print("HUMID: ");
        Serial.println(set_humi_val);
      }
    }
  } else if (select_button == 2) {  // Temperature Adjustments
    if (CLK_state != prev_CLK_state && CLK_state == HIGH) {
      if (digitalRead(DT_PIN) == HIGH) {  // Increase temperature setpoint if within upper limit
        if (set_temp_val < 30) {          // Check upper limit
          set_temp_val++;
          valueChanged = true;
          encoder_Update = true;
        }
      } else {                     // Decrease temperature setpoint if above lower limit
        if (set_temp_val > -30) {  // Check lower limit
          set_temp_val--;
          valueChanged = true;
          encoder_Update = true;
        }
      }
      if (valueChanged) {  // Update the display and serial output if the temperature value changed
        lcd.setCursor(11, 0);
        lcd.print("Temp");
        lcd.setCursor(16, 0);
        lcd.print("   ");  // Clear previous value
        lcd.setCursor(16, 0);
        lcd.print(set_temp_val);

        Serial.print("TEMP: ");
        Serial.println(set_temp_val);
      }
    }
  }
  if (valueChanged) {  // Save New Setpoints to Permanent Memory
    if (select_button == 1) {
      preferences.putInt("humidity", set_humi_val);  // Save new humidity value
      Serial.println("Humid Save");
      preferences.putBool("encoder_update", encoder_Update);  // Save encoder update flag
    } else if (select_button == 2) {
      preferences.putInt("temperature", set_temp_val);  // Save new temperature value
      Serial.println("TEMP Saved");
      preferences.putBool("encoder_update", encoder_Update);  // Save encoder update flag
    }
  }
}

/*
  Function Display CurrentReadings on Screen
  It displays --> Temp, Humi, Currents, Voltages, Power, LightIntensity
  Based on the value of scroll_val, it cycles through different sets of data to be displayed.
*/
void disply_lcd(float insInner_T, float insInner_H, float insOuter_T, float insOuter_H, float insSolar_V, float insBattery_V, float insFridge_V, float insSolar_I, float insBattery_I, float insFridge_I, float insLightIntensityF, float comp1, float comp2, float comp3, float comp4, float temp1, float temp2, float temp3, float temp4) {
  // Power Calculations (P = V*I)
  float sP = insSolar_V * insSolar_I;
  float bP = insBattery_V * insBattery_I;
  float fP = insFridge_V * insFridge_I;

  // Battery Level
  float insBatLevelF = (insBattery_V / 29) * 100;
  int insBatLevel = int(insBatLevelF);

  // LightIntensity in Integer
  int insLightIntensity = int(insLightIntensityF);

  // Clear previous values
  lcd.setCursor(4, 2);
  lcd.print("      ");
  lcd.setCursor(14, 2);
  lcd.print("      ");
  lcd.setCursor(4, 3);
  lcd.print("      ");
  lcd.setCursor(14, 3);
  lcd.print("      ");

  // Display based on Scroll_vals
  if (scroll_val == 0) {
    // Disp InOut Temp&Humid
    lcd.setCursor(0, 2);
    lcd.print("i.T ");
    lcd.print(insInner_T);
    lcd.setCursor(10, 2);
    lcd.print("o.T ");
    lcd.print(insOuter_T);
    lcd.setCursor(0, 3);
    lcd.print("i.H ");
    lcd.print(insInner_H);
    lcd.setCursor(10, 3);
    lcd.print("o.H ");
    lcd.print(insOuter_H);
  } else if (scroll_val == 1) {  // Disp Voltages
    lcd.setCursor(0, 2);
    lcd.print("s.V ");
    lcd.print(insSolar_V);
    lcd.setCursor(10, 2);
    lcd.print("b.V ");
    lcd.print(insBattery_V);
    lcd.setCursor(0, 3);
    lcd.print("f.V ");
    lcd.print(insFridge_V);
    lcd.setCursor(10, 3);
    lcd.print("L.i ");
    lcd.print(insLightIntensity);
  } else if (scroll_val == 2) {  // Disp Currents
    lcd.setCursor(0, 2);
    lcd.print("s.I ");
    lcd.print(insSolar_I);
    lcd.setCursor(10, 2);
    lcd.print("b.I ");
    lcd.print(insBattery_I);
    lcd.setCursor(0, 3);
    lcd.print("f.I ");
    lcd.print(insFridge_I);
    lcd.setCursor(10, 3);
    lcd.print("B.% ");
    lcd.print(insBatLevel);
  } else if (scroll_val == 3) {  // Disp Power
    lcd.setCursor(0, 2);
    lcd.print("s.P ");
    lcd.print(sP);
    lcd.setCursor(10, 2);
    lcd.print("b.P ");
    lcd.print(bP);
    lcd.setCursor(0, 3);
    lcd.print("f.P ");
    lcd.print(fP);
    lcd.setCursor(10, 3);
    lcd.print("B.% ");
    lcd.print(insBatLevel);
  } else if (scroll_val == 4) {  // Disp Compressors Current
    lcd.setCursor(0, 2);
    lcd.print("c1I ");
    lcd.print(comp1);
    lcd.setCursor(10, 2);
    lcd.print("c2I ");
    lcd.print(comp2);
    lcd.setCursor(0, 3);
    lcd.print("c3I ");
    lcd.print(comp3);
    lcd.setCursor(10, 3);
    lcd.print("c4I ");
    lcd.print(comp4);
  } else if (scroll_val == 5) {  // Disp Evaporation Plates Temperature
    lcd.setCursor(0, 2);
    lcd.print("c1T ");
    lcd.print(temp1);
    lcd.setCursor(10, 2);
    lcd.print("c2T ");
    lcd.print(temp2);
    lcd.setCursor(0, 3);
    lcd.print("c3T ");
    lcd.print(temp3);
    lcd.setCursor(10, 3);
    lcd.print("c4T ");
    lcd.print(temp4);
  }
  delay(200);
}

/*
  Scrolling Function manages display on LCD, including time, WiFi connection status, and Readings.
  User Interaction with a scrolling button to cycle b/w pages
*/
void scrolling(float insInner_T, float insInner_H, float insOuter_T, float insOuter_H, float insSolar_V, float insBattery_V, float insFridge_V, float insSolar_I, float insBattery_I, float insFridge_I, float insLightIntensity, float comp1, float comp2, float comp3, float comp4, float temp1, float temp2, float temp3, float temp4) {
  // current time as string
  String c_time = time();
  // Variable to store WiFi connection status
  String connection;
  // Check if WiFi is connected and update the connection status accordingly
  if (WiFi.status() != WL_CONNECTED) {
    connection = "WiFi -> NC";  // NC: Not Connected
  } else {
    connection = "WiFi ->  C";  // C: Connected
  }
  // Display the current time on the LCD
  lcd.setCursor(0, 1);
  lcd.print(c_time);
  // Display the WiFi connection status on the LCD
  lcd.setCursor(10, 1);
  lcd.print(connection);
  // Handle button presses to cycle through the scroll values (0 to 3) for displaying different screens
  if (scroll.isPressed() && scroll_val == 0) {
    scroll_val = 1;
  } else if (scroll.isPressed() && scroll_val == 1) {
    scroll_val = 2;
  } else if (scroll.isPressed() && scroll_val == 2) {
    scroll_val = 3;
  } else if (scroll.isPressed() && scroll_val == 3) {
    scroll_val = 4;
  } else if (scroll.isPressed() && scroll_val == 4) {
    scroll_val = 5;
  } else if (scroll.isPressed() && scroll_val == 5) {
    scroll_val = 0;
  }
  // To display on Screen
  disply_lcd(insInner_T, insInner_H, insOuter_T, insOuter_H, insSolar_V, insBattery_V, insFridge_V, insSolar_I, insBattery_I, insFridge_I, insLightIntensity, comp1, comp2, comp3, comp4, temp1, temp2, temp3, temp4);
}

/*
  Selection Function is used to Select the Setpoint Parameters
  Either the Humid or Temp
  On LCD a Star will indicate the selection
*/
void selection() {
  // Button Pressed and What is Selected Previously
  if (button.isPressed() && select_button == 0) {
    select_button = 1;  // Set selection to mode 1 (e.g., adjust humidity)
    lcd.setCursor(5, 0);
    lcd.print("*");  // Mark selection mode 1 with an asterisk
    lcd.setCursor(15, 0);
    lcd.print(" ");
  } else if (button.isPressed() && select_button == 1) {
    select_button = 2;  // Set selection to mode 2 (e.g., adjust temperature)
    lcd.setCursor(5, 0);
    lcd.print(" ");
    lcd.setCursor(15, 0);
    lcd.print("*");  // Disp Star on Second Selection
  } else if (button.isPressed() && select_button == 2) {
    select_button = 0;  // Reset selection (no adjustment mode selected)
    lcd.setCursor(5, 0);
    lcd.print(" ");  // Clear mark from mode 2's position
    lcd.setCursor(15, 0);
    lcd.print(" ");  // Clear mark from mode 1's position
  }
  // Adjust the Setpoints
  setting_setpoints();
}


/*
  Setup Function Init the Routine and Setup the Controller
  Init all the IO Pins, Relays and Sensors
  Init permanent Memory
  Init WiFi, make a WiFi Connection
  Init SD Card, Real Time Clock and LCDs
*/
void setup() {
  Serial.begin(115200);
  delay(500);

  // Resolution Setup for the Current Sensor
  // analogReadResolution(12);

  // Relay Pin Mode
  pinMode(RELAY_PIN_1, OUTPUT);
  pinMode(RELAY_PIN_2, OUTPUT);
  pinMode(RELAY_PIN_3, OUTPUT);

  /*
  Init Solar and Fridge Relay ON (HIGH)
  Init Humidifier Relay OFF
  */
  digitalWrite(RELAY_PIN_1, HIGH);  // Solar SSR (HIGH --> ON)
  digitalWrite(RELAY_PIN_2, HIGH);  // Fridge SSR (HIGH --> ON)
  digitalWrite(RELAY_PIN_3, HIGH);  // Humidifire normal relay (HIGH --> OFF)
  pinMode(13, INPUT_PULLUP);        // Init Door Sensor
  delay(200);

  Wire.begin(21, 22);         // Init I2C Pins
  dht1.begin();               // Init Temp&Humi IN Sensor
  dht2.begin();               // Init Temp&Humi OUT Sensor
  if (!Solar_Curr.begin()) {  // Init Solar Current Sensor
    Serial.println("Failed to find Solar Current Sensor");
  }
  // if (!Battery_Curr.begin()) {  // Init Battery Current Sensor       // this sensor is removed
  //   Serial.println("Failed to find Battery Current Sensor");
  // }
  if (!Fridge_Curr.begin()) {  // Init Fridge Current Sensor
    Serial.println("Failed to find Fridge Current Sensor");
  }
  if (!lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {  // Init Light Sensors
    Serial.println(F("Failed to initialize light sensor!"));
  } else {
    Serial.println(F("Light sensor initialized."));
  }
  if (!rtc.begin()) {  // Init RTC
    Serial.println("Couldn't find DS3231 RTC");
  }
  WiFi.begin(ssid, password);  // Init WiFi
  if (!SD.begin(SD_CS)) {      // Init SD Card
    Serial.println("Card Mount Failed");
  }

  // Create Data Storage File in SD, if NO WIFI Data Store here
  File file = SD.open("/data.csv");
  if (!file) {
    Serial.println("File doesn't exist, creating file...");
    writeFile(SD, "/data.csv", "Date,	Time,	In_temp,	In_Humi,	Out_temp,	Out_Humi,	solar_voltage,	solar_current,	battery_voltage,	battery_current,	fridge_voltage,	fridge_current,	solar_power,	battery_power,	fridge_power,	Battery_percentage, Battery_IO_Status,	Light_Intensity,	door_open_duration, I_comp1, I_comp2, I_comp3, I_comp4, T_comp1, T_comp2, T_comp3, T_comp4\r\n");
  } else {
    Serial.println("File already exists");
  }
  file.close();

  // Init Encoder
  pinMode(CLK_PIN, INPUT);
  pinMode(DT_PIN, INPUT);
  button.setDebounceTime(100);
  scroll.setDebounceTime(0);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  prev_CLK_state = digitalRead(CLK_PIN);

  // Permanent Memory Storage
  preferences.begin("my-app", false);                                      // Use "my-app" as a namespace for your application
  set_humi_val = preferences.getInt("humidity", set_humi_val);             // Default to 0 if not set
  set_temp_val = preferences.getInt("temperature", set_temp_val);          // Default to 0 if not set
  encoder_Update = preferences.getBool("encoder_update", encoder_Update);  // Default is false if not set

  // Thermocouple Setup
  thermoCouple.begin();
  numberOfDevices = thermoCouple.getDeviceCount();  // this will check the no of thermocouple terminated
  Serial.print("Locating devices...");
  Serial.print("Found ");
  Serial.print(numberOfDevices, DEC);
  Serial.println(" devices.");
  for (int i = 0; i < numberOfDevices; i++) {
    // Search the pin4 (onewire) for address
    if (thermoCouple.getAddress(tempDeviceAddress, i)) {
      Serial.print("Found device ");
      Serial.print(i, DEC);
      Serial.print(" with address: ");
      printAddress(tempDeviceAddress);
      Serial.println();
    } else {
      Serial.print("Found ghost device at ");
      Serial.print(i, DEC);
      Serial.print(" but could not detect address. Check power and cabling");
    }
  }


  // Displying it here, becuase in loop we can not display since encoders :-(
  lcd.setCursor(0, 0);
  lcd.print("Humid ");
  lcd.setCursor(7, 0);
  lcd.print("   ");
  lcd.setCursor(7, 0);
  lcd.print(set_humi_val);
  lcd.setCursor(11, 0);
  lcd.print("Temp ");
  lcd.setCursor(16, 0);
  lcd.print("    ");
  lcd.setCursor(16, 0);
  lcd.print(set_temp_val);
}


/*
  updateDoorState function Monitor and Track Door Status
  Calc Time of Open Door.
  Milis() used to not halt the process
*/

// Global variables to keep track of the door state and timing
bool doorIsOpen = false;                     // Current state of the door (false = closed, true = open)
unsigned long doorLastStateChangedTime = 0;  // Last time the door state changed
unsigned long doorOpenDuration = 0;          // Accumulated time the door has been open, in milliseconds

void updateDoorState() {
  bool currentDoorState = digitalRead(13);  // HIGH means door open, LOW means closed
  unsigned long currentTime = millis();

  if (currentDoorState != doorIsOpen) {  // Door state has changed
    if (currentDoorState) {
      // Door just opened
      doorLastStateChangedTime = currentTime;
    } else {
      // Door just closed, calculate final open duration
      doorOpenDuration += currentTime - doorLastStateChangedTime;
    }
    doorIsOpen = currentDoorState;
  } else if (doorIsOpen) {
    // Door remains open, update duration continuously
    // This continuously updates the duration as long as the door is open
    doorOpenDuration += currentTime - doorLastStateChangedTime;
    doorLastStateChangedTime = currentTime;
  }
}

/*
  instantReadings take reading from Sensors
  Calc power
  Control the 3 relays
  Send Data to Cloud or SD Card for Data Logging
*/

// Global Values for instantReadings
unsigned long INS_lastUpdateTime = 0;
const long INS_updateInterval = 5 * 1000;  // 5 seconds
float INS_sumInner_T = 0, INS_sumInner_H = 0, INS_sumOuter_T = 0, INS_sumOuter_H = 0;
float INS_sumSolar_V = 0, INS_sumBattery_V = 0, INS_Battery_Percent, INS_sumFridge_V = 0;
float INS_sumSolar_I = 0, INS_sumBattery_I = 0, INS_sumFridge_I = 0;
float INS_solar_P = 0, INS_Battery_P = 0, INS_Fridge_P = 0, INS_Battery_In_out = 0;
float INS_comp1_curr = 0, INS_comp2_curr = 0, INS_comp3_curr = 0, INS_comp4_curr = 0;
float INS_sumTemp1 = 0, INS_sumTemp2 = 0, INS_sumTemp3 = 0, INS_sumTemp4 = 0;
float INS_sumLightIntensity = 0;
int INS_readingCount = 0;
float insInner_T;
float insInner_H;
float insOuter_T;
float insOuter_H;

void instantReadings() {
  // Sensor Readings
  unsigned long currentTime = millis();
  float Temp1 = dht1.readTemperature();
  float Humi1 = dht1.readHumidity();
  float Temp2 = dht2.readTemperature();
  float Humi2 = dht2.readHumidity();
  float solarVoltage = readVoltage(36, R1_S, R2_S);
  float batteryVoltage = readVoltage(35, R1_B, R2_B);
  float fridgeVoltage = readVoltage(34, R1_F, R2_F);
  float solarCurrent = readCurrent(Solar_Curr, "SOLAR");
  // float batteryCurrent = readCurrent(Battery_Curr);      // Sensor is removed, whereas, logic is embedded
  float fridgeCurrent = readCurrent(Fridge_Curr, "FRIDGE");
  float lightIntensity = lightMeter.readLightLevel();

  // Battery Current Logic
  float batteryCurrent = solarCurrent - fridgeCurrent;

  // Current Individual Reading
  // float comp1_curr = comp_curr(CURR_COMP1);
  // Serial.print("Current Comp1: ");
  // Serial.println(comp1_curr);
  // float comp2_curr = comp_curr(CURR_COMP2);
  // Serial.print("Current Comp2: ");
  // Serial.println(comp2_curr);
  // float comp3_curr = comp_curr(CURR_COMP3);
  // Serial.print("Current Comp3: ");
  // Serial.println(comp3_curr);
  // float comp4_curr = comp_curr(CURR_COMP4);
  // Serial.print("Current Comp4: ");
  // Serial.println(comp4_curr);
  float comp1_curr = 10;
  float comp2_curr = 10;
  float comp3_curr = 10;
  float comp4_curr = 10;

  // Get Temp from thermoCouple
  float *temps = getPlatesTemperatures();
  float temp1 = temps[0];
  float temp2 = temps[1];
  float temp3 = temps[2];
  float temp4 = temps[3];

  // Stary Currents
  if (solarCurrent >= -1 && solarCurrent <= 1) {
    solarCurrent = 0;
  }
  if (batteryCurrent >= -1 && batteryCurrent <= 1) {
    batteryCurrent = 0;
  }
  if (fridgeCurrent > -1 && fridgeCurrent <= 1) {
    fridgeCurrent = 0;
  }

  // Only allow Scrolling when controller is not setting setpoints (Temp&Humid)
  if (select_button == 0) {
    scrolling(Temp1, Humi1, Temp2, Humi2, solarVoltage, batteryVoltage, fridgeVoltage, solarCurrent, batteryCurrent, fridgeCurrent, lightIntensity, comp1_curr, comp2_curr, comp3_curr, comp4_curr, temp1, temp2, temp3, temp4);
  }

  // Accumulate all the Sensor Readings
  if (currentTime - INS_lastUpdateTime < INS_updateInterval) {
    // Replace invalid readings (NaN: if the DHT is broken or not connected) with previous averages to avoid distortion
    if (isnan(Temp1)) {
      Temp1 = insInner_T;
    }
    INS_sumInner_T += Temp1;
    if (isnan(Humi1)) {
      Humi1 = insInner_H;
    }
    INS_sumInner_H += Humi1;
    if (isnan(Temp2)) {
      Temp2 = insOuter_T;
    }
    INS_sumOuter_T += Temp2;
    if (isnan(Humi2)) {
      Humi2 = insOuter_H;
    }
    INS_sumOuter_H += Humi2;

    INS_sumSolar_V += solarVoltage;
    INS_sumBattery_V += batteryVoltage;
    INS_sumFridge_V += fridgeVoltage;
    INS_sumSolar_I += solarCurrent;
    INS_sumBattery_I += batteryCurrent;
    INS_sumFridge_I += fridgeCurrent;
    INS_sumLightIntensity += lightIntensity;
    INS_comp1_curr += comp1_curr;
    INS_comp2_curr += comp2_curr;
    INS_comp3_curr += comp3_curr;
    INS_comp4_curr += comp4_curr;
    INS_sumTemp1 += temp1;
    INS_sumTemp2 += temp2;
    INS_sumTemp3 += temp3;
    INS_sumTemp4 += temp4;


    INS_readingCount++;
  } else if (INS_readingCount > 0) {
    // Calculate averages
    insInner_T = INS_sumInner_T / INS_readingCount;
    insInner_H = INS_sumInner_H / INS_readingCount;
    insOuter_T = INS_sumOuter_T / INS_readingCount;
    insOuter_H = INS_sumOuter_H / INS_readingCount;
    float insSolar_V = INS_sumSolar_V / INS_readingCount;
    float insBattery_V = INS_sumBattery_V / INS_readingCount;
    float insFridge_V = INS_sumFridge_V / INS_readingCount;
    float insSolar_I = INS_sumSolar_I / INS_readingCount;
    float insBattery_I = INS_sumBattery_I / INS_readingCount;
    float insFridge_I = INS_sumFridge_I / INS_readingCount;
    float insLightIntensity = INS_sumLightIntensity / INS_readingCount;

    float insCompCurr1 = INS_comp1_curr / INS_readingCount;
    float insCompCurr2 = INS_comp2_curr / INS_readingCount;
    float insCompCurr3 = INS_comp3_curr / INS_readingCount;
    float insCompCurr4 = INS_comp4_curr / INS_readingCount;

    float insTemp1 = INS_sumTemp1 / INS_readingCount;
    float insTemp2 = INS_sumTemp2 / INS_readingCount;
    float insTemp3 = INS_sumTemp3 / INS_readingCount;
    float insTemp4 = INS_sumTemp4 / INS_readingCount;


    // Stary Currents
    if (insSolar_I >= -1 && insSolar_I <= 1) {
      insSolar_I = 0;
    }
    if (insBattery_I >= -1 && insBattery_I <= 1) {
      insBattery_I = 0;
    }
    if (insFridge_I > -1 && insFridge_I <= 1) {
      insFridge_I = 0;
    }

    // Print Readings
    Serial.print("Inner_T: ");
    Serial.println(insInner_T);
    Serial.print("Inner_H: ");
    Serial.println(insInner_H);
    Serial.print("Outer_T: ");
    Serial.println(insOuter_T);
    Serial.print("Outer_H: ");
    Serial.println(insOuter_H);
    Serial.print("Solar_V: ");
    Serial.println(insSolar_V);
    Serial.print("Battery_V: ");
    Serial.println(insBattery_V);
    Serial.print("Fridge_V: ");
    Serial.println(insFridge_V);
    Serial.print("Solar_I: ");
    Serial.println(insSolar_I);
    Serial.print("Battery_I: ");
    Serial.println(insBattery_I);
    Serial.print("Fridge_I: ");
    Serial.println(insFridge_I);
    Serial.print("CurrComp1: ");
    Serial.println(insCompCurr1);
    Serial.print("CurrComp2: ");
    Serial.println(insCompCurr2);
    Serial.print("CurrComp3: ");
    Serial.println(insCompCurr3);
    Serial.print("CurrComp4: ");
    Serial.println(insCompCurr4);
    Serial.print("TempPlate1: ");
    Serial.println(insTemp1);
    Serial.print("TempPlate2: ");
    Serial.println(insTemp2);
    Serial.print("TempPlate3: ");
    Serial.println(insTemp3);
    Serial.print("TempPlate4: ");
    Serial.println(insTemp4);


    // If WiFi Connected, Dump to Cloud
    if (WiFi.status() == WL_CONNECTED) {
      handleThingSpeakCommunication();
    }

    // Logic of Solar Trip and Trig
    if (insBattery_V >= solar_trigger) {
      digitalWrite(RELAY_PIN_1, LOW);
    } else if (insBattery_V < solar_trigger - 4) {
      digitalWrite(RELAY_PIN_1, HIGH);
    }

    // Logic of Fridge Trip and Trig
    if (insInner_T <= set_temp_val) {
      digitalWrite(RELAY_PIN_2, LOW);
    } else if (insInner_T > (set_temp_val + 8)) {
      digitalWrite(RELAY_PIN_2, HIGH);
    }

    // Logic of Humidifire Trip and Trig
    if (insInner_H <= set_humi_val) {
      digitalWrite(RELAY_PIN_3, LOW);  // ON
    } else if (insInner_H >= (set_humi_val + 10)) {
      digitalWrite(RELAY_PIN_3, HIGH);  // off
    }

    // Reset accumulators and count for the next cycle
    INS_sumInner_T = 0;
    INS_sumInner_H = 0;
    INS_sumOuter_T = 0;
    INS_sumOuter_H = 0;
    INS_sumSolar_V = 0;
    INS_sumBattery_V = 0;
    INS_sumFridge_V = 0;
    INS_sumSolar_I = 0;
    INS_sumBattery_I = 0;
    INS_sumFridge_I = 0;
    INS_sumLightIntensity = 0;
    INS_readingCount = 0;
    INS_comp1_curr = 0;
    INS_comp2_curr = 0;
    INS_comp3_curr = 0;
    INS_comp4_curr = 0;
    INS_sumTemp1 = 0;
    INS_sumTemp2 = 0;
    INS_sumTemp3 = 0;
    INS_sumTemp4 = 0;
    INS_lastUpdateTime = currentTime;  // Update the last update time to the current time
  }
}


/* 
  averageReadings Function accumulate all Instant Reading
  Take Avg for a selected time
  Dump Data to the cloud or to SD Card
*/

// Global Vatiables
unsigned long AVG_lastUpdateTime = 0;
const long AVG_updateInterval = 1000 * 60 * 5;  // 5 minutes in milliseconds
float AVG_sumInner_T = 0, AVG_sumInner_H = 0, AVG_sumOuter_T = 0, AVG_sumOuter_H = 0;
float AVG_sumSolar_V = 0, AVG_sumBattery_V = 0, AVG_Battery_Percent, AVG_sumFridge_V = 0;
float AVG_sumSolar_I = 0, AVG_sumBattery_I = 0, AVG_sumFridge_I = 0;
float AVG_solar_P = 0, AVG_Battery_P = 0, AVG_Fridge_P = 0;
float AVG_comp1_curr = 0, AVG_comp2_curr = 0, AVG_comp3_curr = 0, AVG_comp4_curr = 0;
float AVG_sumTemp1 = 0, AVG_sumTemp2 = 0, AVG_sumTemp3 = 0, AVG_sumTemp4 = 0;
float AVG_sumLightIntensity = 0;
int AVG_readingCount = 0;
float avgInner_T;
float avgInner_H;
float avgOuter_T;
float avgOuter_H;
String AVG_Battery_In_out;
void averageReadings() {
  unsigned long currentTime = millis();

  if (currentTime - AVG_lastUpdateTime < AVG_updateInterval) {  // Check that time interval has passed?
    // Still within the 5-minute window; accumulate readings

    // Sensor Readings
    float Temp1 = dht1.readTemperature();
    float Humi1 = dht1.readHumidity();
    float Temp2 = dht2.readTemperature();
    float Humi2 = dht2.readHumidity();

    float solarVoltage = readVoltage(36, R1_S, R2_S);
    float batteryVoltage = readVoltage(35, R1_B, R2_B);
    float fridgeVoltage = readVoltage(34, R1_F, R2_F);

    float solarCurrent = readCurrent(Solar_Curr, "solar");
    // float batteryCurrent = readCurrent(Battery_Curr); // Sensor is removed, A logic is embedded for this
    float fridgeCurrent = readCurrent(Fridge_Curr, "fridge");

    // Battery Current
    float batteryCurrent = solarCurrent - fridgeCurrent;

    float lightIntensity = lightMeter.readLightLevel();

    // float comp1_curr = comp_curr(CURR_COMP1);
    // float comp2_curr = comp_curr(CURR_COMP2);
    // float comp3_curr = comp_curr(CURR_COMP3);
    // float comp4_curr = comp_curr(CURR_COMP4);
    float comp1_curr = 110;
    float comp2_curr = 110;
    float comp3_curr = 110;
    float comp4_curr = 110;

    float *temps = getPlatesTemperatures();
    float temp1 = temps[0];
    float temp2 = temps[1];
    float temp3 = temps[2];
    float temp4 = temps[3];

    // Handle NAN Reading (if Sensors Broke and Not Working)
    if (isnan(Temp1)) {
      Temp1 = avgInner_T;
    }
    AVG_sumInner_T += Temp1;
    if (isnan(Humi1)) {
      Humi1 = avgInner_H;
    }
    AVG_sumInner_H += Humi1;
    if (isnan(Temp2)) {
      Temp2 = avgOuter_T;
    }
    AVG_sumOuter_T += Temp2;
    if (isnan(Humi2)) {
      Humi2 = avgOuter_H;
    }

    // Accumulate Readings
    AVG_sumOuter_H += Humi2;
    AVG_sumSolar_V += solarVoltage;
    AVG_sumBattery_V += batteryVoltage;
    AVG_sumFridge_V += fridgeVoltage;
    AVG_sumSolar_I += solarCurrent;
    AVG_sumBattery_I += batteryCurrent;
    AVG_sumFridge_I += fridgeCurrent;
    AVG_sumLightIntensity += lightIntensity;
    AVG_comp1_curr += comp1_curr;
    AVG_comp2_curr += comp2_curr;
    AVG_comp3_curr += comp3_curr;
    AVG_comp4_curr += comp4_curr;
    AVG_sumTemp1 += temp1;
    AVG_sumTemp2 += temp2;
    AVG_sumTemp3 += temp3;
    AVG_sumTemp4 += temp4;
    AVG_readingCount++;


  } else if (AVG_readingCount > 0) {
    // 5 minutes have passed and there are readings to average

    // Calculate averages
    avgInner_T = AVG_sumInner_T / AVG_readingCount;
    avgInner_H = AVG_sumInner_H / AVG_readingCount;
    avgOuter_T = AVG_sumOuter_T / AVG_readingCount;
    avgOuter_H = AVG_sumOuter_H / AVG_readingCount;
    float avgSolar_V = AVG_sumSolar_V / AVG_readingCount;
    float avgBattery_V = AVG_sumBattery_V / AVG_readingCount;
    float avgFridge_V = AVG_sumFridge_V / AVG_readingCount;
    float avgSolar_I = AVG_sumSolar_I / AVG_readingCount;
    float avgBattery_I = AVG_sumBattery_I / AVG_readingCount;
    float avgFridge_I = AVG_sumFridge_I / AVG_readingCount;
    float avgLightIntensity = AVG_sumLightIntensity / AVG_readingCount;
    float avgCompCurr1 = AVG_comp1_curr / AVG_readingCount;
    float avgCompCurr2 = AVG_comp2_curr / AVG_readingCount;
    float avgCompCurr3 = AVG_comp3_curr / AVG_readingCount;
    float avgCompCurr4 = AVG_comp4_curr / AVG_readingCount;
    float avgTemp1 = AVG_sumTemp1 / AVG_readingCount;
    float avgTemp2 = AVG_sumTemp2 / AVG_readingCount;
    float avgTemp3 = AVG_sumTemp3 / AVG_readingCount;
    float avgTemp4 = AVG_sumTemp4 / AVG_readingCount;
    float doorOpenDurationSeconds = doorOpenDuration / 1000.0;

    // Stary Currents
    if (avgSolar_I >= -1 && avgSolar_I <= 1) {
      avgSolar_I = 0;
    }
    if (avgBattery_I >= -1 && avgBattery_I <= 1) {
      avgBattery_I = 0;
    }
    if (avgFridge_I >= -1 && avgFridge_I <= 1) {
      avgFridge_I = 0;
    }

    // Calculate power and battery percentage
    AVG_solar_P = avgSolar_V * avgSolar_I;
    AVG_Battery_P = avgBattery_V * avgBattery_I;
    AVG_Fridge_P = avgFridge_V * avgFridge_I;
    // AVG_Battery_In_out = abs(AVG_solar_P) - abs(AVG_Fridge_P);            // Assuming solar powers battery and fridge consumes from battery  // Convrtign this status to stirng
    AVG_Battery_Percent = ((avgBattery_V - 23.4) / (25.6 - 23.4)) * 100;  // Assuming 25.6V is 100% charged
    // Log or use the averages as needed...
    String current_time = time();
    String current_date = date();
    if (avgBattery_I > 0) {
      AVG_Battery_In_out = 'Charging';
    } else {
      AVG_Battery_In_out = 'Discharging';
    }


    // if Internet is Connected or NOT
    bool isConnected = wifi_connection();
    Serial.println(isConnected);

    if (isConnected == 1) {
      // Check SD Card and Send its data to cloud
      SDtoCloud();
      toCloud(current_date, current_time, avgInner_T, avgInner_H, avgOuter_T, avgOuter_H, avgSolar_V, avgSolar_I, avgBattery_V, avgBattery_I, avgFridge_V, avgFridge_I, AVG_solar_P, AVG_Battery_P, AVG_Fridge_P, AVG_Battery_Percent, AVG_Battery_In_out, avgLightIntensity, doorOpenDurationSeconds, avgCompCurr1, avgCompCurr2, avgCompCurr3, avgCompCurr4, avgTemp1, avgTemp2, avgTemp3, avgTemp4);
    } else {
      toSDcard(current_date, current_time, avgInner_T, avgInner_H, avgOuter_T, avgOuter_H, avgSolar_V, avgSolar_I, avgBattery_V, avgBattery_I, avgFridge_V, avgFridge_I, AVG_solar_P, AVG_Battery_P, AVG_Fridge_P, AVG_Battery_Percent, AVG_Battery_In_out, avgLightIntensity, doorOpenDurationSeconds, avgCompCurr1, avgCompCurr2, avgCompCurr3, avgCompCurr4, avgTemp1, avgTemp2, avgTemp3, avgTemp4);
    }

    // Reset accumulators and count for the next cycle
    AVG_sumInner_T = 0;
    AVG_sumInner_H = 0;
    AVG_sumOuter_T = 0;
    AVG_sumOuter_H = 0;
    AVG_sumSolar_V = 0;
    AVG_sumBattery_V = 0;
    AVG_sumFridge_V = 0;
    AVG_sumSolar_I = 0;
    AVG_sumBattery_I = 0;
    AVG_sumFridge_I = 0;
    AVG_comp1_curr = 0;
    AVG_comp2_curr = 0;
    AVG_comp3_curr = 0;
    AVG_comp4_curr = 0;
    AVG_sumTemp1 = 0;
    AVG_sumTemp2 = 0;
    AVG_sumTemp3 = 0;
    AVG_sumTemp4 = 0;
    AVG_sumLightIntensity = 0;
    AVG_readingCount = 0;
    doorOpenDuration = 0;
    AVG_lastUpdateTime = currentTime;  // Update the last update time to the current time
  }
}

/* 
  Function to get the time from RTC
  Stroes in DateTime Data Format
  Parse it and convert to String
*/

String time() {
  DateTime now = rtc.now();
  String timeStr = "";

  // Parsing to String
  if (now.hour() < 10) timeStr += "0";  // Add leading zero for hours
  timeStr += now.hour();
  timeStr += ":";

  if (now.minute() < 10) timeStr += "0";  // Add leading zero for minutes
  timeStr += now.minute();

  return timeStr;
}

/* 
  Function to get the time from RTC
  Stroes in DateTime Data Format
  Parse it and convert to String
*/
String date() {

  DateTime now = rtc.now();
  String dateStr = "";

  // Parsing to String
  if (now.day() < 10) dateStr += "0";  // Add leading zero for day
  dateStr += now.day();
  dateStr += "-";
  if (now.month() < 10) dateStr += "0";  // Add leading zero for month
  dateStr += now.month();
  dateStr += "-";
  dateStr += now.year();

  return dateStr;
}


/*
  toCloud function upload the Data to Cloud
  all humid, temp, current and Voltages are uploaded to cloud
*/
void toCloud(String date, String time, float tin, float hin, float tout, float hout, float sv, float si, float bv, float bi, float fv, float fi, float sp, float bp, float fp, float bper, String BIOS, float li, float Door, float c_comp1, float c_comp2, float c_comp3, float c_comp4, float t_comp1, float t_comp2, float t_comp3, float t_comp4) {
  lcd.setCursor(0, 2);
  lcd.print("                    ");
  lcd.setCursor(0, 3);
  lcd.print("                    ");
  lcd.setCursor(0, 2);
  lcd.print("UPLOADING TO CLOUD");

  if (!client.connect(host, httpsPort)) {
    Serial.println("connection failed");
    return;
  }

  // Include all parameters in the URL
  String url = "/macros/s/" + GAS_ID + "/exec?"
               + "date=" + date
               + "&time=" + time
               + "&in_temp=" + String(tin)
               + "&in_humi=" + String(hin)
               + "&out_temp=" + String(tout)
               + "&out_humi=" + String(hout)
               + "&solar_voltage=" + String(sv)
               + "&solar_current=" + String(si)
               + "&battery_voltage=" + String(bv)
               + "&battery_current=" + String(bi)
               + "&fridge_voltage=" + String(fv)
               + "&fridge_current=" + String(fi)
               + "&solar_power=" + String(sp)
               + "&battery_power=" + String(bp)
               + "&fridge_power=" + String(fp)
               + "&battery_percentage=" + String(bper)
               + "&battery_io_status=" + String(BIOS)
               + "&light_intensity=" + String(li)
               + "&door_open_duration=" + String(Door)
               + "&current_comp1=" + String(c_comp1)
               + "&current_comp2=" + String(c_comp2)
               + "&current_comp3=" + String(c_comp3)
               + "&current_comp4=" + String(c_comp4)
               + "&temp_c1=" + String(t_comp1)
               + "&temp_c2=" + String(t_comp2)
               + "&temp_c3=" + String(t_comp3)
               + "&temp_c4=" + String(t_comp4);

  client.print(String("GET ") + url + " HTTP/1.1\r\n"
               + "Host: " + host + "\r\n"
               + "User-Agent: ESP32Client\r\n"
               + "Connection: close\r\n\r\n");

  while (client.connected()) {
    String line = client.readStringUntil('\n');
    if (line == "\r") {
      break;
    }
  }
  String line = client.readStringUntil('\n');
  Serial.println(line);
  client.stop();
  Serial.println("closing connection");
}



/*
  toCloud function upload the Data to Cloud
  all humid, temp, current and Voltages are uploaded to cloud
*/
void toSDcard(String date, String time, float tin, float hin, float tout, float hout, float sv, float si, float bv, float bi, float fv, float fi, float sp, float bp, float fp, float bper, String BIOS, float li, float Door, float c_comp1, float c_comp2, float c_comp3, float c_comp4, float t_comp1, float t_comp2, float t_comp3, float t_comp4) {
  lcd.setCursor(0, 2);
  lcd.print("                    ");
  lcd.setCursor(0, 3);
  lcd.print("                    ");
  lcd.setCursor(0, 2);
  lcd.print("UPLOADING SD CARD");
  String dataMessage = date + "," + time + "," + String(tin) + "," + String(hin) + "," + String(tout) + "," + String(hout) + "," + String(sv) + "," + String(si) + "," + String(bv) + "," + String(bi) + "," + String(fv) + "," + String(fi) + "," + String(sp) + "," + String(bp) + "," + String(fp) + "," + String(bper) + "," + String(BIOS) + "," + String(li) + "," + String(Door) + "," + String(c_comp1) + "," + String(c_comp2) + "," + String(c_comp3) + "," + String(c_comp4) + "," + String(t_comp1) + "," + String(t_comp2) + "," + String(t_comp3) + "," + String(t_comp4) + "\r\n";


  if (!SD.begin(SD_CS)) {
    lcd.setCursor(0, 3);
    lcd.print("Mount Failed ...");
    Serial.println("SD Card Mount Failed");
    return;  // Exit if the SD card cannot be initialized
  }

  File file = SD.open("/data.csv", FILE_APPEND);
  if (!file) {
    lcd.setCursor(0, 3);
    lcd.print("Fail to open file");
    Serial.println("Failed to open file for appending");
    return;  // Exit if the file cannot be opened
  }

  if (file.print(dataMessage)) {
    lcd.setCursor(0, 3);
    lcd.print("Saved Successful");
    Serial.println("Message appended");
  } else {
    lcd.setCursor(0, 3);
    lcd.print("Saving Failed");
    Serial.println("Append failed");
  }
  file.close();  // Close the file after appending the message
}

/*
  wifi_connection Establish a WiFi Connection 
  and Blink the builtIn light
   
*/
bool wifi_connection() {
  bool isConnected = false;
  int connection_time = 0;

  while (WiFi.status() != WL_CONNECTED && connection_time < 3) {
    WiFi.begin(ssid, password);                              // Try to start the WiFi connection
    delay(1500);                                             // Delay for 1500 milliseconds
    digitalWrite(ON_Board_LED, !digitalRead(ON_Board_LED));  // Toggle LED to indicate trying to connect
    connection_time += 1;                                    // Increment connection time by 50 ms
  }

  if (WiFi.status() == WL_CONNECTED) {
    digitalWrite(ON_Board_LED, HIGH);  // Turn on LED to indicate successful connection
    // Serial.println("WiFi connected via void loop");
    client.setInsecure();  // Assuming 'client' is defined elsewhere
    isConnected = true;    // Set flag to indicate connection
  } else {
    digitalWrite(ON_Board_LED, LOW);  // Turn off LED to indicate failed connection
    isConnected = false;
  }
  return isConnected;
}


/*
  SDtoCloud function upload data from SD Card to Cloud
*/
void SDtoCloud() {
  File file = SD.open("/data.csv");
  if (!file) {
    Serial.println("Failed to open file");
    return;
  }

  bool isFirstLine = true;
  bool isAnyline = false;
  while (file.available()) {
    String line = file.readStringUntil('\n');

    // Skip the first line (column titles)
    if (isFirstLine) {
      isFirstLine = false;
      continue;
    }
    // Parse the CSV line into individual values
    int lastIndex = 0, index;
    String params[19];  // Update the size based on the new number of parameters
    int i = 0;

    while ((index = line.indexOf(',', lastIndex)) != -1) {
      params[i++] = line.substring(lastIndex, index);
      lastIndex = index + 1;
    }
    params[i] = line.substring(lastIndex);  // Last value

    // Update parameter names and ensure all new fields are included
    String url = "/macros/s/" + GAS_ID + "/exec?"
                 + "date=" + params[0]
                 + "&time=" + params[1]
                 + "&in_temp=" + params[2]
                 + "&in_humi=" + params[3]
                 + "&out_temp=" + params[4]
                 + "&out_humi=" + params[5]
                 + "&solar_voltage=" + params[6]
                 + "&solar_current=" + params[7]
                 + "&battery_voltage=" + params[8]
                 + "&battery_current=" + params[9]
                 + "&fridge_voltage=" + params[10]
                 + "&fridge_current=" + params[11]
                 + "&solar_power=" + params[12]
                 + "&battery_power=" + params[13]
                 + "&fridge_power=" + params[14]
                 + "&battery_percentage=" + params[15]
                 + "&battery_io_status=" + params[16]
                 + "&light_intensity=" + params[17]
                 + "&door_open_duration=" + params[18]
                 + "&current_comp1=" + params[19]
                 + "&current_comp2=" + params[20]
                 + "&current_comp3=" + params[21]
                 + "&current_comp4=" + params[22]
                 + "&temp_c1=" + params[23]
                 + "&temp_c2=" + params[24]
                 + "&temp_c3=" + params[25]
                 + "&temp_c4=" + params[26];

    // Send the data to Google Cloud
    if (!client.connect(host, httpsPort)) {
      Serial.println("Connection failed");
      continue;
    }
    client.print(String("GET ") + url + " HTTP/1.1\r\n" + "Host: " + host + "\r\n" + "User-Agent: ESP32Client\r\n" + "Connection: close\r\n\r\n");

    // Wait for the response and then close the connection
    while (client.connected()) {
      String line = client.readStringUntil('\n');
      if (line == "\r") {
        break;
      }
    }
    line = client.readStringUntil('\n');
    Serial.println(line);
    client.stop();
    Serial.println("Closing connection");
    isAnyline = true;


    // Delay for 1.5 seconds after each upload to avoid overwhelming the server
    delay(1500);
  }
  file.close();
  if (isAnyline) {
    resetCSVFile();
    Serial.println("CSV file reset after data upload.");
  } else {
    Serial.println("No data rows to upload. CSV file not reset.");
  }
}




/*
  resetCSVGile fucntion delete the CSV file and make a new CSV file
  This is the only was to reomve all the data from a CSV File
*/
void resetCSVFile() {
  // Re-create the .csv file with only the first row
  SD.remove("/data.csv");
  writeFile(SD, "/data.csv", "Date,	Time,	In_temp,	In_Humi,	Out_temp,	Out_Humi,	solar_voltage,	solar_current,	battery_voltage,	Battery_Percentage,	battery_current,	fridge_voltage,	fridge_current,	solar_power,	battery_power,	fridge_power,	Battery_IO_Status,	Light_Intensity,	door_open_duration\r\n");
}

/*
  writeFile Function writes content into a file
*/
void writeFile(fs::FS &fs, const char *path, const char *message) {
  Serial.printf("Writing file: %s\n", path);
  File file = fs.open(path, FILE_WRITE);
  if (!file) {
    Serial.println("Failed to open file for writing");
    return;
  }
  if (file.print(message)) {
    Serial.println("File written");
  } else {
    Serial.println("Write failed");
  }
  file.close();
}


/*
  appendFile will wirte the latest readings into the last row of the file
*/
void appendFile(fs::FS &fs, const char *path, const char *message) {
  Serial.printf("Appending to file: %s\n", path);
  File file = fs.open(path, FILE_APPEND);
  if (!file) {
    Serial.println("Failed to open file for appending");
    return;
  }
  if (file.print(message)) {
    Serial.println("Message appended");
  } else {
    Serial.println("Append failed");
  }
  file.close();
}

/*
  button_check functin actually reads the encoder
  and set the values as in selection part
*/
void button_check() {
  CLK_state = digitalRead(CLK_PIN);
  selection();
  prev_CLK_state = CLK_state;
}


/*
  loop() will call all the functions
  it init both buttons on top of DAQ
  It calls instant and avg Reading function
  updates the door state
*/
void loop() {
  button.loop();
  scroll.loop();
  button_check();
  // float c1 = comp_curr(CURR_COMP1);
  // Serial.print("COMPRESSOR1: LOOP: ");
  // Serial.println(c1);
  instantReadings();
  averageReadings();
  updateDoorState();
}

/*
  Making a connection with ThingSpeak Cloud
*/
void handleThingSpeakCommunication() {
  if (WiFi.status() == WL_CONNECTED) {
    if (encoder_Update) {
      writeToThingSpeak(set_humi_val, set_temp_val);
      encoder_Update = false;  // Reset the flag after updating
      preferences.putBool("encoder_update", encoder_Update);
    } else {
      readFromThingSpeak();
    }
  } else {
    Serial.println("WiFi not connected.");
  }
}



/* 
  Writing data to the ThingSpeak Cloud
*/
void writeToThingSpeak(float humi, float temp) {
  HTTPClient http;
  String url = String("http://") + server + "/update?api_key=" + writeApiKey + "&field1=" + humi + "&field2=" + temp;
  http.begin(url);
  int httpResponseCode = http.GET();

  if (httpResponseCode == 200) {
    Serial.println("Data sent successfully");
  } else {
    Serial.print("Error in sending data: ");
    Serial.println(httpResponseCode);
  }
  http.end();
}


/* 
  Reading data from ThingSpeak cloud to ESP32
*/
void readFromThingSpeak() {
  HTTPClient http;
  String url = String("http://") + server + "/channels/2483348/feeds/last.json?api_key=" + readApiKey;
  http.begin(url);
  int httpResponseCode = http.GET();

  if (httpResponseCode == 200) {
    String payload = http.getString();

    StaticJsonDocument<512> doc;  // Adjust size based on your JSON document
    DeserializationError error = deserializeJson(doc, payload);

    if (error) {
      Serial.print(F("deserializeJson() failed: "));
      Serial.println(error.f_str());
      return;
    }

    // Extract the values. Replace "field1" and "field2" with your actual ThingSpeak field names
    int humi = doc["field1"].as<int>();
    int temp = doc["field2"].as<int>();

    // Update your variables
    set_humi_val = humi;
    set_temp_val = temp;

    // Save the updated values back to NVM
    preferences.putInt("humidity", set_humi_val);
    preferences.putInt("temperature", set_temp_val);

    Serial.println("Read from thingspeak:Data read successfully");
    // Serial.print("Humidity: ");
    // Serial.println(set_humi_val);
    // Serial.print("Temperature: ");
    // Serial.println(set_temp_val);
    lcd.setCursor(6, 0);
    lcd.print("    ");  // Clear previous value
    lcd.setCursor(6, 0);
    lcd.print(set_humi_val);
    lcd.setCursor(16, 0);
    lcd.print("   ");  // Clear previous value
    lcd.setCursor(16, 0);
    lcd.print(set_temp_val);

  } else {
    Serial.print("Error in reading data: ");
    Serial.println(httpResponseCode);
  }
  http.end();
}
// this code was written by Engr.Abdullah abid , Engr.aabid721@gmail.com; +92 300 4174 288