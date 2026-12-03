/*
Creado por: José David Vargas García
Fecha de creación: 3/Dic/2026
Funcionalidad: Se conecta a la thingsboard usando el protocolo de MQTT. Además es resistente
a la desconexión del router.
Versión: 2.3.11
*/
#define MI_RED "RED"          //Este valor más los dos a continuación deben cambiarse por la red
#define MI_CLAVE "CONTRASEÑA" //contraseña y token del thingsboard respectivo.
#define MI_TOKEN "TOKEN"

#include <WiFi.h>
#include <PubSubClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

WiFiClient espClient;
PubSubClient client(espClient);

//void callback(char* topic, byte* payload, unsigned int length){

//}

void vTelemetria(void *pvParameters){
  
  for( ;; ){
    while(WiFi.status() != WL_CONNECTED){
      WiFi.begin(MI_RED, MI_CLAVE);
      //Serial.println(". ");
      vTaskDelay(pdMS_TO_TICKS(5000));
    }
    while(!client.connected()){
      client.connect("ESP32_Riego", MI_TOKEN, NULL);
      vTaskDelay(pdMS_TO_TICKS(5000));
      Serial.println(client.state());
    }
    //client.subscribe("v1/devices/me/rpc/request/+");
    client.loop();
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);

  //pinMode(2, OUTPUT);

  client.setServer("thingsboard.cloud", 1883);
  //client.setCallback(callback);

  xTaskCreatePinnedToCore(vTelemetria, "telemetria", 8192, NULL, 1, NULL, 0);
}

void loop() {
  // put your main code here, to run repeatedly:

}
