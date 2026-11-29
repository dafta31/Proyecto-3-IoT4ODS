/*
Creado por: José David Vargas García
Fecha de creación: 29/Nov/2026
Funcionalidad: Utilizando el sensor de humedad YL-69 y el ADS1015, lee los valores
de humedad utilizando Tasks de FreeRTOS y los imprime en el monitor serial de Arduino.
Versión: 2.3.11
*/
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

#include <Adafruit_ADS1X15.h>
#include <Wire.h>

Adafruit_ADS1015 ads;

void vReadHumidityTask(void *pvParameters){
  for( ;; ){
    int16_t raw = ads.readADC_SingleEnded(0);
    float volts = ads.computeVolts(raw);
    Serial.print("Valor crudo: ");
    Serial.println(raw);
    Serial.print("Valor en voltios: ");
    Serial.println(volts);

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

void setup() {
  // put your setup code here, to run once:
  //Inicialización serial monitor
  Serial.begin(115200);

  //Asignación de los pines SDA, SCL(en ese orden)
  Wire.begin(21,22);

  //Inicialización del ADS
  if (!ads.begin()) {
    Serial.println("Failed to initialize ADS.");
    while (1);
  }
  //Asignación de ganacia del ADS
  ads.setGain(GAIN_ONE);

  //Creación de las tareas
  xTaskCreatePinnedToCore(vReadHumidityTask, "sensor", 4096, NULL, 2, NULL, 1);

}

void loop() {
  // put your main code here, to run repeatedly:

}
