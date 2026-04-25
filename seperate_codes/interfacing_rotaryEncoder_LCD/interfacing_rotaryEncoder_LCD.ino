#include <ezButton.h>
#include <Preferences.h>  // For Permanent Memory
#include <Wire.h>
#include <LiquidCrystal_I2C.h>


#define CLK_PIN 17
#define DT_PIN 16
#define SW_PIN 0   // lxcd black scl par hai



volatile int select_button = 0;

int set_humi_val = 0;
int set_temp_val = 0;
int set_humi;
int set_temp;  // only for disply
int CLK_state;
int prev_CLK_state;

ezButton button(SW_PIN);
Preferences preferences;
LiquidCrystal_I2C lcd(0x27, 20, 4);


void setup() {
  Serial.begin(115200);
  pinMode(CLK_PIN, INPUT);
  pinMode(DT_PIN, INPUT);
  button.setDebounceTime(100);
  lcd.init();
  lcd.backlight();
  lcd.clear();



  prev_CLK_state = digitalRead(CLK_PIN);
  // attachInterrupt(digitalPinToInterrupt(SW_PIN), selection, RISING);

  // for Storing the values in the permamnent memory
  preferences.begin("my-app", false);                              // Use "my-app" as a namespace for your application
  set_humi_val = preferences.getInt("humidity", set_humi_val);     // Default to 0 if not set
  set_temp_val = preferences.getInt("temperature", set_temp_val);  // Default to 0 if not set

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

void loop() {
  button.loop();



  CLK_state = digitalRead(CLK_PIN);
  selection();
  prev_CLK_state = CLK_state;

  // disp_lcd();


  // preferences.end();
}

void setting_setpoints() {
  bool valueChanged = false;

  if (select_button == 1) { // Humidity adjustment
    if (CLK_state != prev_CLK_state && CLK_state == HIGH) {
      if (digitalRead(DT_PIN) == HIGH) {
        if (set_humi_val < 100) { // Check upper limit
          set_humi_val++;  // Increase value
          valueChanged = true;
        }
      } else {
        if (set_humi_val > 0) { // Check lower limit
          set_humi_val--;  // Decrease Value
          valueChanged = true;
        }
      }
      if (valueChanged) {
        lcd.setCursor(0, 0);
        lcd.print("Humid");
        lcd.setCursor(6, 0);
        lcd.print("    "); // Clear previous value
        lcd.setCursor(6, 0);
        lcd.print(set_humi_val);

        Serial.print("HUMID: ");
        Serial.println(set_humi_val);
      }
    }
  } else if (select_button == 2) { // Temperature adjustment
    if (CLK_state != prev_CLK_state && CLK_state == HIGH) {
      if (digitalRead(DT_PIN) == HIGH) {
        if (set_temp_val < 30) { // Check upper limit
          set_temp_val++;
          valueChanged = true;
        }
      } else {
        if (set_temp_val > -30) { // Check lower limit
          set_temp_val--;
          valueChanged = true;
        }
      }
      if (valueChanged) {
        lcd.setCursor(11, 0);
        lcd.print("Temp");
        lcd.setCursor(16, 0);
        lcd.print("   "); // Clear previous value
        lcd.setCursor(16, 0);
        lcd.print(set_temp_val);

        Serial.print("TEMP: ");
        Serial.println(set_temp_val);
      }
    }
  }

  if (valueChanged) {
    if (select_button == 1) {
      preferences.putInt("humidity", set_humi_val);
      Serial.println("Humid Save");
    } else if (select_button == 2) {
      preferences.putInt("temperature", set_temp_val);
      Serial.println("TEMP Saved");
    }
  }
}



void selection() {
  // Serial.println("___FUCNTION EXECUTED____");
  // delay(100);
  if (button.isPressed() && select_button == 0) {
    select_button = 1;
    lcd.setCursor(5, 0);
    lcd.print("*");
    lcd.setCursor(15, 0);
    lcd.print(" ");
  } else if (button.isPressed() && select_button == 1) {
    select_button = 2;
    lcd.setCursor(5, 0);
    lcd.print(" ");
    lcd.setCursor(15, 0);
    lcd.print("*");
  } else if (button.isPressed() && select_button == 2) {
    select_button = 0;
    lcd.setCursor(5, 0);
    lcd.print(" ");
    lcd.setCursor(15, 0);
    lcd.print(" ");
  }
  setting_setpoints();
}

void disp_lcd() {
  lcd.setCursor(1, 3);
  lcd.print("Uzair");
}
