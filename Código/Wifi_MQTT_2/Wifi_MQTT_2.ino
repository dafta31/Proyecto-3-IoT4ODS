/*
Creado por: José David Vargas García
Fecha de creación: 3/Dic/2026
Funcionalidad: Se conecta a la thingsboard usando el protocolo de MQTT. Además es resistente
a la desconexión del router.
Versión: 2.3.11
*/
#define MI_RED "Belkin89"          //Este valor más los dos a continuación deben cambiarse por la red
#define MI_CLAVE "prosperidad82" //contraseña y token del thingsboard respectivo.
#define MI_TOKEN "LELwSNsg8JS0S4ES3W0V"

#include <WiFi.h>
#include <PubSubClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

WiFiClient espClient;
PubSubClient client(espClient);

//void callback(char* topic, byte* payload, unsigned int length){

//}

void vTelemetria(void *pvParameters){
  const uint32_t ESPERA_INICIAL = 1000;   // ms entre intentos al empezar
  const uint32_t ESPERA_MAXIMA  = 30000;  // ms, tope de espera entre intentos
  uint32_t esperaReintento = ESPERA_INICIAL;
  uint32_t ultimoIntento   = 0;

  for( ;; ){
    // 1) Primero se garantiza el WiFi
    while(WiFi.status() != WL_CONNECTED){
      WiFi.begin(MI_RED, MI_CLAVE);
      vTaskDelay(pdMS_TO_TICKS(5000));
    }

    // 2) Después se atiende MQTT sin bloquear
    if(!client.connected()){
      if(millis() - ultimoIntento >= esperaReintento){
        ultimoIntento = millis();
        Serial.print("MQTT: conectando... ");

        if(client.connect("ESP32_Riego", MI_TOKEN, NULL)){
          Serial.println("OK");
          esperaReintento = ESPERA_INICIAL;               // se reinicia el backoff
          // client.subscribe("v1/devices/me/rpc/request/+"); // se suscribe UNA vez por conexión
        } else {
          Serial.print("fallo, rc=");
          Serial.println(client.state());
          esperaReintento = (esperaReintento * 2 > ESPERA_MAXIMA)
                              ? ESPERA_MAXIMA
                              : esperaReintento * 2;      // 1s, 2s, 4s, 8s... hasta 30s
        }
      }
    } else {
      client.loop();                                      // solo se llama si hay conexión
    }

    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);

  //pinMode(2, OUTPUT);

  client.setServer("thingsboard.cloud", 1883);
  client.setSocketTimeout(5);  // segundos; por defecto un connect() fallido puede bloquear hasta 15 s
  //client.setCallback(callback);

  xTaskCreatePinnedToCore(vTelemetria, "telemetria", 8192, NULL, 1, NULL, 0);
}

void loop() {

}