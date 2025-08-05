#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define BLYNK_TEMPLATE_ID "TMPLohC53C5q"
#define BLYNK_TEMPLATE_NAME "Cong To 1 Pha TM03"
#define BLYNK_AUTH_TOKEN "B1-hTGldYAubSKhKbEtFEXE5x1GRAzOK"

#define Device_Name "HĐH Nhúng TGT - 48"

#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <TimeLib.h>
#include <WidgetRTC.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFiManager.h>
#include <EEPROM.h>

char auth[] = BLYNK_AUTH_TOKEN;

BlynkTimer timer;
WidgetRTC rtc;

#include <PZEM004Tv30.h>

#define PZEM_RX_PIN 16  // GPIO16 (RX2)
#define PZEM_TX_PIN 17  // GPIO17 (TX2)
#define configWifi  0   // GPIO0

#define PZEM_SERIAL Serial2
#define CONSOLE_SERIAL Serial
PZEM004Tv30 pzem(PZEM_SERIAL, PZEM_RX_PIN, PZEM_TX_PIN);

WiFiManager wifiManager;

float voltage, current, power, energy, frequency, pf;
float Energy_today, Energy_Yesterday, Energy_This_month, Energy_Last_month, energy_log_day, energy_log_month;

int conv1 = 0, conv2 = 0, d_hour = 0, d_day = 0;

String currentTime, currentDate;

void clockDisplay() {
  currentTime = String(hour()) + ":" + minute() + ":" + second();
  currentDate = String(day()) + "/" + month() + "/" + year();
}

BLYNK_CONNECTED() {
  rtc.begin();
}

BLYNK_WRITE(V10) {  
  if (param.asInt() == 1) {
    pzem.resetEnergy();
    Energy_Yesterday = 0;
    Energy_Last_month = 0;
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(configWifi, INPUT);
  EEPROM.begin(512);
  loadSettings();

  wifiManager.setConfigPortalTimeout(60);  

  if (!wifiManager.autoConnect(Device_Name)) {
    Serial.println("failed to connect and hit timeout");
    ESP.restart();
    delay(5000);
  }
  Blynk.begin(auth, WiFi.SSID().c_str(), WiFi.psk().c_str());
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  lcd.backlight();
  lcd.init();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("    NHOM  48    ");
  lcd.setCursor(0, 1);
  lcd.print("ESP32 - FreeRTOS");
  delay(3000);
  lcd.clear();
  setSyncInterval(10 * 60);  

  xTaskCreatePinnedToCore(
    TaskReadPZEM,    /* Task function. */
    "TaskReadPZEM",  /* name of task. */
    10000,           /* Stack size of task */
    NULL,            /* parameter of the task */
    1,               /* priority of the task */
    NULL,            /* Task handle to keep track of created task */
    1);              /* pin task to core 1 */

  xTaskCreatePinnedToCore(
    TaskUpdateLCD,   /* Task function. */
    "TaskUpdateLCD", /* name of task. */
    10000,           /* Stack size of task */
    NULL,            /* parameter of the task */
    1,               /* priority of the task */
    NULL,            /* Task handle to keep track of created task */
    1);              /* pin task to core 1 */

  xTaskCreatePinnedToCore(
    TaskSendBlynk,   /* Task function. */
    "TaskSendBlynk", /* name of task. */
    10000,           /* Stack size of task */
    NULL,            /* parameter of the task */
    1,               /* priority of the task */
    NULL,            /* Task handle to keep track of created task */
    1);              /* pin task to core 1 */

  xTaskCreatePinnedToCore(
    TaskButtonScan,  /* Task function. */
    "TaskButtonScan",/* name of task. */
    10000,           /* Stack size of task */
    NULL,            /* parameter of the task */
    1,               /* priority of the task */
    NULL,            /* Task handle to keep track of created task */
    1);              /* pin task to core 1 */

  xTaskCreatePinnedToCore(
    TaskUpdateTime,  /* Task function. */
    "TaskUpdateTime",/* name of task. */
    10000,           /* Stack size of task */
    NULL,            /* parameter of the task */
    1,               /* priority of the task */
    NULL,            /* Task handle to keep track of created task */
    1);              /* pin task to core 1 */
}

void loop() {
  // Không làm gì trong loop vì chúng ta đã tạo các task FreeRTOS
  delay(1);
}

void TaskReadPZEM(void *pvParameters) {
  for (;;) {
    Serial.println("Reading PZEM data...");
    voltage = pzem.voltage();
    current = pzem.current();
    power = pzem.power();
    energy = pzem.energy();
    frequency = pzem.frequency();
    pf = pzem.pf();
    Serial.print("Voltage: ");
    Serial.println(voltage);
    Serial.print("Current: ");
    Serial.println(current);
    Serial.print("Power: ");
    Serial.println(power);
    Serial.print("Energy: ");
    Serial.println(energy);
    Serial.print("Frequency: ");
    Serial.println(frequency);
    Serial.print("PF: ");
    Serial.println(pf);
    energy_calculate();
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void TaskUpdateLCD(void *pvParameters) {
  for (;;) {
    if (isnan(voltage)) {
      lcd.setCursor(0, 0);
      lcd.print("  CHUA KET NOI  ");
      lcd.setCursor(0, 1);
      lcd.print("      PZEM      ");
    } else {
      lcd.setCursor(0, 0);
      lcd.print(voltage, 0);
      lcd.print("V ");
      lcd.setCursor(5, 0);
      lcd.print(current, 1);
      lcd.print("A");
      padding100(current);
      lcd.setCursor(11, 0);
      lcd.print(power, 0);
      lcd.print("W");
      padding1000(power);
      lcd.setCursor(0, 1);
      lcd.print(frequency, 0);
      lcd.print("Hz ");
      lcd.setCursor(5, 1);
      lcd.print(pf, 2);
      lcd.print(" ");
      lcd.setCursor(10, 1);
      lcd.print(energy, 2);
      lcd.print("kW");
      padding1000(energy);
    }
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void TaskSendBlynk(void *pvParameters) {
  for (;;) {
    sendBlynk();
    Blynk.run();
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void TaskButtonScan(void *pvParameters) {
  int buttonState = 0;                // Trạng thái của nút SW1
  int previousButtonState = 1;        // Trạng thái trước đó của nút SW1
  unsigned long buttonPressTime = 0;  // Thời điểm nút SW1 được nhấn

  for (;;) {
    buttonState = digitalRead(configWifi);  // Đọc trạng thái của nút SW1

    // Kiểm tra nếu nút SW1 được nhấn
    if (buttonState != previousButtonState) {
      if (buttonState == LOW) {
        buttonPressTime = millis();  // Lưu thời điểm nút SW1 được nhấn
      } else {
        unsigned long buttonHoldTime = millis() - buttonPressTime;  // Tính thời gian nút SW1 được nhấn giữ

        // Kiểm tra nếu thời gian giữ nút SW1 là 5 giây (5000ms)
        if (buttonHoldTime >= 3000) {
          // thực hiện lệnh nhấn giữ 5s tại đây
          WiFiManager wifiManager;

          Serial.println("RESET WIFI");
          delay(3000);
          wifiManager.resetSettings();
          // reset and try again, or maybe put it to deep sleep
          ESP.restart();
          delay(5000);
          //}//

          // if you get here you have connected to the WiFi
          Serial.println("connected...yeey :)");
        }
      }
    }

    previousButtonState = buttonState;  // Lưu trạng thái trước đó của nút SW1
    vTaskDelay(50 / portTICK_PERIOD_MS); // Chống dội nút
  }
}

void TaskUpdateTime(void *pvParameters) {
  for (;;) {
    clockDisplay();
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void sendBlynk() {
  Blynk.virtualWrite(V0, voltage);
  Blynk.virtualWrite(V1, current);
  Blynk.virtualWrite(V2, power);
  Blynk.virtualWrite(V3, energy);
  Blynk.virtualWrite(V4, frequency);
  Blynk.virtualWrite(V5, pf);
  Blynk.virtualWrite(V6, Energy_today);
  Blynk.virtualWrite(V7, Energy_Yesterday);
  Blynk.virtualWrite(V8, Energy_This_month);
  Blynk.virtualWrite(V9, Energy_Last_month);
  Blynk.virtualWrite(V11, 2 * (WiFi.RSSI() + 100));
  Blynk.virtualWrite(V12, currentTime);
  Blynk.virtualWrite(V13, currentDate);
}

void energy_calculate() {
  Energy_today = energy - energy_log_day;
  if (hour() != 0) {
    d_hour = 1;
  }

  if ((hour() == 0) && (d_hour == 1)) {
    Energy_Yesterday = Energy_today;
    Energy_today = 0;
    energy_log_day = energy;
    d_hour = 0;
  }

  Energy_This_month = energy - energy_log_month;
  if (day() != 1) {
    d_day = 1;
  }

  if ((day() == 1) && (d_day == 1)) {
    Energy_Last_month = Energy_This_month;
    Energy_This_month = 0;
    energy_log_month = energy;
    d_day = 0;
  }

  Serial.print("Hour: ");
  Serial.print(hour());
  Serial.print(" | d_hour: ");
  Serial.println(d_hour);
  saveSettings();
}

void padding1000(int padVar) {
  if (padVar < 10) {
    lcd.print("   ");
  } else if (padVar < 100) {
    lcd.print("  ");
  } else if (padVar < 1000) {
    lcd.print(" ");
  }
}
void padding100(int padVar) {
  if (padVar < 10) {
    lcd.print("  ");
  } else if (padVar < 100) {
    lcd.print(" ");
  }
}
void padding10(int padVar) {
  if (padVar < 10) {
    lcd.print(" ");
  }
}

void loadSettings() {
  Energy_today = EEPROM.read(0) + (EEPROM.read(1) * .01);
  Energy_Yesterday = EEPROM.read(2) + (EEPROM.read(3) * .01);
  Energy_This_month = EEPROM.read(4) + (EEPROM.read(5) * .01);
  Energy_Last_month = EEPROM.read(6) + (EEPROM.read(7) * .01);
}

void saveSettings() {
  conv1 = Energy_today * 100;
  conv2 = conv1 % 100;
  EEPROM.write(0, Energy_today);
  EEPROM.write(1, conv2);

  conv1 = Energy_Yesterday * 100;
  conv2 = conv1 % 100;
  EEPROM.write(2, Energy_Yesterday);
  EEPROM.write(3, conv2);

  conv1 = Energy_This_month * 100;
  conv2 = conv1 % 100;
  EEPROM.write(4, Energy_This_month);
  EEPROM.write(5, conv2);

  conv1 = Energy_Last_month * 100;
  conv2 = conv1 % 100;
  EEPROM.write(6, Energy_Last_month);
  EEPROM.write(7, conv2);
  EEPROM.commit();  //Saves setting changes to flash memory
}

void saveAutoloadSettings() {
  //  EEPROM.write(11,flashMemLoad);       //STORE: Enable autoload
  //EEPROM.commit();                     //Saves setting changes to flash memory
}