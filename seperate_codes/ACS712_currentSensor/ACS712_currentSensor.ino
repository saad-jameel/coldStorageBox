// // Measure current with ACS712
// // and print on Serial Monitor
// const int nSamples = 1000;
// const float vcc = 3.3;
// const int adcMax = 4095; //2047;      // 1023;

// const float sens = 0.185;  // 5A
// //const float sens = 0.100;  // 20A
// //const float sens = 0.66;  // 30A

// #define comp1 15

// float avg() {
//   float val = 0;
//   for (int i = 0; i < nSamples; i++) {
//     val += analogRead(comp1);
//     delay(1);
//   }
//   return val / adcMax / nSamples;
// }

// void setup() {
//   Serial.begin(9600);
//   Serial.println("ACS-712 Starting");
// }

// void loop() {
//   float cur = (vcc / 2 - vcc * avg()) / sens;
//   Serial.print("Current:");
//   Serial.println(cur);
// }


/*
  CHECKING ANALOG PIN VOLTAGE
*/
// const int nSamples = 1000;
// const float vcc = 5;
// const int adcMax = 4095; // 12-bit ADC for ESP32

// #define comp1 15 // Change this to another pin if necessary

// float avg() {
//   float val = 0;
//   for (int i = 0; i < nSamples; i++) {
//     val += analogRead(comp1);
//     delay(1);
//   }
//   return val / nSamples; // Return average ADC value
// }

// void setup() {
//   Serial.begin(9600);
//   Serial.println("Starting Voltage Measurement");

//   // Optional: Set the pin mode, though analogRead should configure this automatically
//   // pinMode(comp1, INPUT);

//   // Set internal pull-up or pull-down if needed to avoid floating state
// //   pinMode(comp1, INPUT_PULLDOWN); // or INPUT_PULLUP
// }

// void loop() {
//   float rawADC = avg(); // Average raw ADC value
//   float voltage = (rawADC / adcMax) * vcc; // Convert raw value to voltage
//   Serial.print("Voltage on Pin ");
//   Serial.print(comp1);
//   Serial.print(": ");
//   Serial.println(voltage, 3); // Print voltage with 3 decimal places
//   delay(1000); // Print every second
// }


// /*
//   Interfacing ACS712 Current Sensor
// */

// #define SENSOR_PIN 39
//   // ADC pin where the sensor output is connected
// #define COMPENSATION_FACTOR_H 1
// #define COMPENSATION_FACTOR_L 1.105
// #define NO_SAMPLE 50

// void setup() {
//   Serial.begin(115200);      // Start serial communication for debugging
//   analogReadResolution(12);  // Set ADC resolution (12-bit for ESP32)
// }

// void loop() {
//   float voltage = 0;
//   long sum = 0;
//   for (int i = 0; i < NO_SAMPLE; i++) {
//     sum += analogRead(SENSOR_PIN);
//     delay(1);
//   }
//   int analogValue = sum / NO_SAMPLE;  // Read the analog value from the sensor

//   if (analogValue < 4095 / 2) {
//     voltage = (analogValue / 4095.0) * 3.3 * COMPENSATION_FACTOR_L;  // Convert ADC value to voltage (3.3V reference)
//   } else {
//     voltage = (analogValue / 4095.0) * 3.3 * COMPENSATION_FACTOR_H;  // Convert ADC value to voltage (3.3V reference)
//   }


//   // Current equation based on sensor characteristics
//   float current = (voltage - 1.69) / 0.33;  //  2 * (voltage - 2.4);  // I = 2 * (V - 2.4)

//   // current = round(current * 5.0) / 5.0;
//   // Serial.print("Analog Value: ");
//   // Serial.println(analogValue);
//   Serial.print(" Voltage: ");
//   Serial.print(voltage, 3);
//   Serial.print("V Current: ");
//   Serial.print(current, 1);
//   Serial.println("A");

//   delay(1000);  // Wait for 1 second before next reading
// }

/*
  Interfacing Multiple ACS712 Current Sensor
*/

#define SENSOR_PIN1 2
#define SENSOR_PIN2 12
#define SENSOR_PIN3 15
#define SENSOR_PIN4 39
// ADC pin where the sensor output is connected
#define COMPENSATION_FACTOR_H 1
#define COMPENSATION_FACTOR_L 1.105
#define NO_SAMPLE 50

// float voltage = 0;
float comp_curr(int SENSOR_PIN) {
  float voltage = 0;
  long sum = 0;
  Serial.print("Sensor: ");
  Serial.print(SENSOR_PIN);
  for (int i = 0; i < NO_SAMPLE; i++) {
    sum += analogRead(SENSOR_PIN);
    delay(1);
  }
  int analogValue = sum / NO_SAMPLE;  // Avg out all current
  Serial.print(" ANALOG: ");
  Serial.print(analogValue);
  if (analogValue < 4095 / 2) {
    voltage = (analogValue / 4095.0) * 3.3 * COMPENSATION_FACTOR_L;  // Convert ADC value to voltage (3.3V reference)
  } else {
    voltage = (analogValue / 4095.0) * 3.3 * COMPENSATION_FACTOR_H;  // Convert ADC value to voltage (3.3V reference)
  }


  // Current equation based on sensor characteristics

  float current = (voltage - 1.69) / 0.33;  //  2 * (voltage - 2.4);  // I = 2 * (V - 2.4)
  Serial.print(" Volt: ");
  Serial.print(voltage);
  Serial.print(" Current: ");
  Serial.println(current);
  return current;
}


void setup() {
  Serial.begin(115200);  // Start serial communication for debugging
  // analogReadResolution(12);  // Set ADC resolution (12-bit for ESP32)
}

void loop() {
  float volt1 = comp_curr(SENSOR_PIN1);
  float volt2 = comp_curr(SENSOR_PIN2);
  float volt3 = comp_curr(SENSOR_PIN3);
  float volt4 = comp_curr(SENSOR_PIN4);

  // current = round(current * 5.0) / 5.0;
  // Serial.print("Analog Value: ");
  // Serial.println(analogValue);
  // Serial.print(" Voltage: ");
  // Serial.print(voltage, 3);
  // Serial.print("V Current: ");
  // Serial.print(current, 1);
  // Serial.println("A");
  Serial.print("Volt1: ");
  Serial.println(volt1);
  Serial.print("Volt2: ");
  Serial.println(volt2);
  Serial.print("Volt3: ");
  Serial.println(volt3);
  Serial.print("Volt4: ");
  Serial.println(volt4);

  delay(1000);  // Wait for 1 second before next reading
}
