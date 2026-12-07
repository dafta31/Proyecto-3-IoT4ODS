/*
Creado por: José David Vargas García
Fecha de creación: 29/Nov/2026
Funcionalidad: Utilizando el sensor de humedad YL-69 y el ADS1015 e imprimirlos en la pantalla LCD.
Versión: 2.3.11
*/
#define MI_RED "Belkin89"
#define MI_CLAVE "prosperidad82"
#define MI_TOKEN "LELwSNsg8JS0S4ES3W0V"
#define PIN_NIVEL 4
#define PIN_VALVULA 2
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

const int SIN_ORDEN = 0;
const int ORDEN_ENCENDER = 1;
const int ORDEN_APAGAR = 2;

//Sensores
SemaphoreHandle_t xI2CMutex;
QueueHandle_t xBaldeQueue;
QueueHandle_t xTelemetriaQueue;
QueueHandle_t xControlQueue;
QueueHandle_t xComandoQueue;
QueueHandle_t xRespaldoQueue;
QueueHandle_t xEnvioQueue;

Adafruit_ADS1015 ads;
LiquidCrystal_I2C lcd(0x27,16,2);
//Telemetría
WiFiClient espClient;
PubSubClient client(espClient);
bool subscribeActive = false;

struct datosBalde {
  int16_t humedad;
  bool baldeLleno;
};

struct ordenRPC {
  bool esModo;  //true = setModo, false = setOutput
  bool valor;
};

void callback(char* topic, byte* payload, unsigned int length){
  String mensaje = "";
  for(unsigned int i = 0; i < length; i++){
    mensaje += (char)payload[i];
  }
  Serial.println(mensaje);
  ordenRPC orden;
  orden.esModo = (mensaje.indexOf("setModo") != -1);
  orden.valor = (mensaje.indexOf("true") != -1);
  xQueueSend(xComandoQueue, &orden, 0);
}

void vRespaldo(void *pvParameters){
  for( ;; ){
    if(client.connected()){
      datosBalde dato;
      if(xQueueReceive(xRespaldoQueue, &dato, pdMS_TO_TICKS(10)) == pdTRUE){
        xQueueSend(xEnvioQueue, &dato, pdMS_TO_TICKS(10));
      }
    }
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

void vControl(void *pvParameters){
  bool baldeLleno = false;
  bool humedadSeca = false;
  bool modoManual = false;
  bool ordenValvula = false;
  for( ;; ){
    datosBalde dato;
    ordenRPC orden;
    if(xQueueReceive(xControlQueue, &dato, pdMS_TO_TICKS(10)) == pdTRUE){
      baldeLleno = dato.baldeLleno;
      humedadSeca = (dato.humedad > 1400);
    }
    if(xQueueReceive(xComandoQueue, &orden, 0)== pdTRUE){
      if(orden.esModo)
        modoManual = orden.valor;
      else
        ordenValvula = orden.valor;
    }
    bool encender;
    if(!baldeLleno)
      encender = false;
    else if(modoManual)
      encender = ordenValvula;
    else
      encender = humedadSeca;

    digitalWrite(PIN_VALVULA, encender ? LOW : HIGH);
  }
}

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
      subscribeActive = false;
      //if(client.connect("ESP32_Riego", MI_TOKEN, NULL)){
      //  Serial.println("MQTT conectado");
      //}
      client.connect("ESP32_Riego", MI_TOKEN, NULL);
      vTaskDelay(pdMS_TO_TICKS(5000));
      continue;
    }
    if(!subscribeActive){
      client.subscribe("v1/devices/me/rpc/request/+");
      Serial.println("Suscrito a RPC");
      subscribeActive = true;
    }
    //Serial.println(client.state());
    client.loop();
    if(xQueueReceive(xTelemetriaQueue, &dato, pdMS_TO_TICKS(10)) == pdTRUE){
      const char* estadoBalde = dato.baldeLleno ? "true" : "false";
      snprintf(payload, sizeof(payload), "{\"humedad\":%d,\"baldeLleno\":%s}", dato.humedad, estadoBalde);
      client.publish("v1/devices/me/telemetry", payload);
    }
    if(xQueueReceive(xEnvioQueue, &dato, pdMS_TO_TICKS(10)) == pdTRUE){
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
    xQueueSend(xControlQueue, &dato, 0);
    xQueueSend(xRespaldoQueue, &dato, 0);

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
  pinMode(PIN_VALVULA, OUTPUT);
  digitalWrite(PIN_VALVULA,HIGH); //Se apaga la válvula desde el inicio

  client.setServer("thingsboard.cloud", 1883);
  client.setSocketTimeout(5);
  client.setCallback(callback);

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
  xControlQueue = xQueueCreate(10, sizeof(datosBalde));
  xComandoQueue = xQueueCreate(10, sizeof(ordenRPC));
  xRespaldoQueue = xQueueCreate(200, sizeof(datosBalde));
  xEnvioQueue = xQueueCreate(200, sizeof(datosBalde));

  //Creación de las tareas
  xTaskCreatePinnedToCore(vReadSensorsTask, "sensor", 4096, NULL, 3, NULL, 1);
  xTaskCreatePinnedToCore(vPrintSensorLCD, "lcd", 4096, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(vTelemetria, "telemetria", 8192, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(vControl, "control", 4096, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(vRespaldo, "respaldo", 4096, NULL, 0, NULL, 1);

}

void loop() {
  // put your main code here, to run repeatedly:

}
