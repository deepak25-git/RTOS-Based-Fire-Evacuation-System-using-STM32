#include <Arduino.h>
#include <STM32FreeRTOS.h>
#include <Servo.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------------- PIN CONFIG ----------------
#define ONE_WIRE_BUS  D2
#define SMOKE_PIN     A1
#define SERVO_PIN     D9
#define BUZZER_PIN    D8
#define LED_PIN       D7

// ---------------- THRESHOLDS ----------------
#define TEMP_THRESHOLD   35.0
#define SMOKE_THRESHOLD  500

// ---------------- OBJECTS ----------------
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
Servo exitServo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- RTOS ----------------
QueueHandle_t xTempQueue;
QueueHandle_t xSmokeQueue;

volatile bool fireDetected = false;

// ---------------- TASKS ----------------
void TaskSensors(void *pvParameters);
void TaskLogic(void *pvParameters);
void TaskActuators(void *pvParameters);
void TaskLCD(void *pvParameters);

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("SYSTEM_START");

  sensors.begin();

  Wire.begin();
  lcd.init();
  lcd.backlight();

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  exitServo.attach(SERVO_PIN);
  exitServo.write(0);

  xTempQueue = xQueueCreate(1, sizeof(float));
  xSmokeQueue = xQueueCreate(1, sizeof(int));

  if (!xTempQueue || !xSmokeQueue) {
    Serial.println("QUEUE_ERROR");
    while (1);
  }

  xTaskCreate(TaskSensors, "Sensors", 256, NULL, 2, NULL);
  xTaskCreate(TaskLogic, "Logic", 256, NULL, 2, NULL);
  xTaskCreate(TaskActuators, "Act", 256, NULL, 1, NULL);
  xTaskCreate(TaskLCD, "LCD", 256, NULL, 1, NULL);

  vTaskStartScheduler();
}

void loop() {}

// ================= TASK 1 =================
// Sensor Reading
void TaskSensors(void *pvParameters) {
  (void) pvParameters;

  float tempC;
  int smoke;

  vTaskDelay(pdMS_TO_TICKS(500));

  for (;;) {
    sensors.requestTemperatures();
    tempC = sensors.getTempCByIndex(0);

    smoke = analogRead(SMOKE_PIN);

    xQueueOverwrite(xTempQueue, &tempC);
    xQueueOverwrite(xSmokeQueue, &smoke);

    Serial.print("DATA:");
    Serial.print(tempC);
    Serial.print(",");
    Serial.println(smoke);

    vTaskDelay(pdMS_TO_TICKS(1500));
  }
}

// ================= TASK 2 =================
// Fire Detection Logic
void TaskLogic(void *pvParameters) {
  (void) pvParameters;

  float temp;
  int smoke;

  for (;;) {
    xQueuePeek(xTempQueue, &temp, 0);
    xQueuePeek(xSmokeQueue, &smoke, 0);

    if (temp > TEMP_THRESHOLD || smoke > SMOKE_THRESHOLD) {
      if (!fireDetected) {
        fireDetected = true;
        Serial.println("FIRE");   // 🔥 KEY OUTPUT
      }
    } else {
      if (fireDetected) {
        fireDetected = false;
        Serial.println("SAFE");   // ✅ KEY OUTPUT
      }
    }

    vTaskDelay(pdMS_TO_TICKS(300));
  }
}

// ================= TASK 3 =================
// Actuators
void TaskActuators(void *pvParameters) {
  (void) pvParameters;

  bool doorOpen = false;

  for (;;) {
    if (fireDetected) {
      digitalWrite(BUZZER_PIN, HIGH);
      digitalWrite(LED_PIN, HIGH);

      if (!doorOpen) {
        exitServo.write(90);
        doorOpen = true;
      }
    } else {
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(LED_PIN, LOW);

      if (doorOpen) {
        exitServo.write(0);
        doorOpen = false;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

// ================= TASK 4 =================
// LCD Display
void TaskLCD(void *pvParameters) {
  (void) pvParameters;

  float temp;
  int smoke;

  for (;;) {
    xQueuePeek(xTempQueue, &temp, 0);
    xQueuePeek(xSmokeQueue, &smoke, 0);

    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(temp,1);
    lcd.print("C   ");

    lcd.setCursor(0, 1);
    lcd.print("S:");
    lcd.print(smoke);
    lcd.print("   ");

    if (fireDetected) {
      lcd.setCursor(10, 0);
      lcd.print("FIRE ");
    } else {
      lcd.setCursor(10, 0);
      lcd.print("SAFE ");
    }

    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}