/*
Creado por: José David Vargas García
Fecha de creación: 29/Nov/2026
Funcionalidad: Utilizando el sensor de humedad YL-69 y el ADS1015 e imprimirlos en la pantalla LCD.
Versión: 2.3.11
*/
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <Adafruit_ADS1X15.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

SemaphoreHandle_t xI2CMutex;
QueueHandle_t xHumidityQueue;

Adafruit_ADS1015 ads;
LiquidCrystal_I2C lcd(0x27,16,2);

void vReadHumidityTask(void *pvParameters){
  for( ;; ){
    //Se toma el semáforo y se devuelve una vez que se lee el dato.
    xSemaphoreTake(xI2CMutex, portMAX_DELAY);
    int16_t raw = ads.readADC_SingleEnded(0);
    xSemaphoreGive(xI2CMutex);

    //Se anota el mensaje en la cola
    xQueueSend(xHumidityQueue, &raw, portMAX_DELAY);

    float volts = ads.computeVolts(raw);
    //Serial.print("Valor crudo: ");
    //Serial.println(raw);
    //Serial.print("Valor en voltios: ");
    //Serial.println(volts);

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

void vPrintHumidity(void *pvParameters){
  for( ;; ){
    int16_t humedadRecibida;
    xQueueReceive(xHumidityQueue, &humedadRecibida, portMAX_DELAY);

    xSemaphoreTake(xI2CMutex, portMAX_DELAY);
    lcd.setCursor(0,0);//setCursor(columna, fila)
    lcd.print("Humedad:");
    lcd.setCursor(0,1);
    lcd.print("                ");   // Se asegura de no dejar datos anteriores
    lcd.setCursor(0,1); //Hay que devolver el cursos porque queda al final del último mensaje.
    lcd.print(humedadRecibida);
    xSemaphoreGive(xI2CMutex);
  }
}

void setup() {
  // put your setup code here, to run once:
  //Inicialización serial monitor
  Serial.begin(115200);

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
  xHumidityQueue = xQueueCreate(10, sizeof(int16_t));

  //Creación de las tareas
  xTaskCreatePinnedToCore(vReadHumidityTask, "sensor", 4096, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(vPrintHumidity, "lcd", 4096, NULL, 1, NULL, 1);

}

void loop() {
  // put your main code here, to run repeatedly:

}

