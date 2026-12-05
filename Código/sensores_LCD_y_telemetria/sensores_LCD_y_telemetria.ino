/*
Creado por: José David Vargas García
Fecha de creación: 29/Nov/2026
Funcionalidad: Utilizando el sensor de humedad YL-69 y el ADS1015 e imprimirlos en la pantalla LCD.
Versión: 2.3.11
*/
#define MI_RED "MI_RED"
#define MI_CLAVE "MI_CLAVE"
#define MI_TOKEN "MI_TOKEN"
#define PIN_NIVEL 4
//Sensores
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <Adafruit_ADS1X15.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
//Telemetría
#include <WiFi.h>
#include <PubSubClient.h>
//Sensores
SemaphoreHandle_t xI2CMutex;
QueueHandle_t xBaldeQueue;
QueueHandle_t xTelemetriaQueue;

Adafruit_ADS1015 ads;
LiquidCrystal_I2C lcd(0x27,16,2);
//Telemetría
WiFiClient espClient;
PubSubClient client(espClient);

struct datosBalde {
  int16_t humedad;
  bool baldeLleno;
};

void vTelemetria(void *pvParameters){
  datosBalde dato;
  char payload[64];
  for( ;; ){
    if(WiFi.status() != WL_CONNECTED){
      WiFi.begin(MI_RED, MI_CLAVE);
      //Serial.println(". ");
      vTaskDelay(pdMS_TO_TICKS(5000));
      continue;
    }
    if(!client.connected()){
      //if(client.connect("ESP32_Riego", MI_TOKEN, NULL)){
      //  Serial.println("MQTT conectado");
      //}
      client.connect("ESP32_Riego", MI_TOKEN, NULL);
      vTaskDelay(pdMS_TO_TICKS(5000));
      continue;
    }
    //Serial.println(client.state());
    //client.subscribe("v1/devices/me/rpc/request/+");
    client.loop();
    if(xQueueReceive(xTelemetriaQueue, &dato, pdMS_TO_TICKS(10)) == pdTRUE){
      const char* estadoBalde = dato.baldeLleno ? "true" : "false";
      snprintf(payload, sizeof(payload), "{\"humedad\":%d,\"baldeLleno\":%s}", dato.humedad, estadoBalde);
      client.publish("v1/devices/me/telemetry", payload);
    }

    vTaskDelay(pdMS_TO_TICKS(100));
    
  }
}

void vReadSensorsTask(void *pvParameters){
  TickType_t tiempo = xTaskGetTickCount();
  for( ;; ){
    datosBalde dato;
    //Se toma el semáforo y se devuelve una vez que se lee el dato.
    xSemaphoreTake(xI2CMutex, portMAX_DELAY);
    int16_t raw = ads.readADC_SingleEnded(0);
    xSemaphoreGive(xI2CMutex);

    bool baldeLleno = (digitalRead(PIN_NIVEL) == LOW);

    dato.humedad = raw;
    dato.baldeLleno = baldeLleno;

    //Se anota el mensaje en la cola
    xQueueSend(xBaldeQueue, &dato, 0);
    xQueueSend(xTelemetriaQueue, &dato, 0);

    float volts = ads.computeVolts(raw);
    //Serial.print("Valor crudo: ");
    //Serial.println(raw);
    //Serial.print("Valor en voltios: ");
    //Serial.println(volts);

    vTaskDelayUntil(&tiempo, pdMS_TO_TICKS(200));
  }
}

void vPrintSensorLCD(void *pvParameters){
  for( ;; ){
    datosBalde dato;
    xQueueReceive(xBaldeQueue, &dato, portMAX_DELAY);

    xSemaphoreTake(xI2CMutex, portMAX_DELAY);
    //lcd.setCursor(0,0);//setCursor(columna, fila)
    //lcd.print("                ");   // Se asegura de no dejar datos anteriores
    lcd.setCursor(0,0);//setCursor(columna, fila)
    lcd.print("Humedad: ");
    lcd.print(dato.humedad);
    //lcd.setCursor(0,1);
    //lcd.print("                ");
    lcd.setCursor(0,1); //Hay que devolver el cursos porque queda al final del último mensaje.
    lcd.print("Nivel: ");
    if(dato.baldeLleno)
      lcd.print("   Lleno");
    else
      lcd.print("No lleno");

    xSemaphoreGive(xI2CMutex);
  }
}

void setup() {
  // put your setup code here, to run once:
  //Inicialización serial monitor
  Serial.begin(115200);

  pinMode(PIN_NIVEL, INPUT_PULLUP);

  client.setServer("thingsboard.cloud", 1883);
  client.setSocketTimeout(5);

  //Asignación de los pines SDA, SCL(en ese orden)
  Wire.begin(21,22);
  lcd.init();
  lcd.backlight();
  //Encender la pantalla LCD

  //Inicialización del ADS
  if (!ads.begin()) {
    Serial.println("Failed to initialize ADS.");
    while (1);
  }
  //Asignación de ganacia del ADS
  ads.setGain(GAIN_ONE);

  xI2CMutex = xSemaphoreCreateMutex();
  xBaldeQueue = xQueueCreate(10, sizeof(datosBalde));
  xTelemetriaQueue = xQueueCreate(10, sizeof(datosBalde));

  //Creación de las tareas
  xTaskCreatePinnedToCore(vReadSensorsTask, "sensor", 4096, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(vPrintSensorLCD, "lcd", 4096, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(vTelemetria, "telemetria", 8192, NULL, 1, NULL, 0);

}

void loop() {
  // put your main code here, to run repeatedly:

}
