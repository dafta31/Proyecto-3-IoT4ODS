# Bitácora del proyecto: Sistema de riego para Guanacaste

**Materia:** Sistemas embebidos / Proyecto final
**ODS asociado:** 6, Agua limpia y saneamiento (manejo del recurso hídrico y desarrollo sostenible)
**Ubicación del proyecto:** Guanacaste, Costa Rica
**Responsables:** David y Sherman

---

## Registro de actividades

| Fecha | Actividad | Detalle | Costo (CRC) |
|---|---|---|---|
| 11/11/2026 | Adquisición de hardware base | Compra de ESP32, cable de alimentación tipo C y sensor de nivel de agua (lengueta). Prueba inicial de código encendiendo un LED. | 10 000 |
| 12/11/2026 | Pruebas con periféricos y definición del proyecto | Prueba del ESP32 con sensor ultrasónico y servomotor. Definición del proyecto: sistema de riego para Guanacaste, alineado con el ODS 6. | — |
| 13/11/2026 | Adquisición de sensor de humedad | Compra del sensor de humedad YL-69 y del convertidor ADS1015. | 2 500 |
| 17/11/2026 | Preparación de componentes | Soldadura de cables de red a los terminales del sensor de humedad (cables más largos). Soldadura de pines al ADS1015. | — |
| 22/11/2026 | Compra de materiales de plomería | Compra en EPA de una válvula de 1/2" con rosca y una válvula de llenado para inodoro. Compra en Novex de un reductor de 3/4" y un conector macho-macho de 1/2". | 6060 |
| 23/11/2026 | Adquisición de electroválvula | Compra de la electroválvula. | 7 000 |
| 25/11/2026 | Adquisición de recipientes y brocas | Compra en Envases Costa Rica (Fátima) de dos tarros de 1 galón y dos brocas para madera de 5/8" y 3/4". | — |
| 26/11/2026 | Ajuste de dimensiones | Las perforaciones con las brocas de 5/8" y 3/4" resultaron insuficientes para los componentes. Compra de brocas de 7/8" y 1". | — |
| 27/11/2026 | Armado de la maqueta y circuito | Perforación lateral del tarro de 1 galón con broca de 7/8" e instalación del sensor de nivel de agua. Ampliación del orificio inferior con la misma broca para que calce el válvula de llenado con su empaque. Compra de reductor de 7/8" a 1" (1 000 CRC). Armado del circuito con pantalla LCD, sensor de humedad y ESP32. | 1 000 |
| 27/11/2026 | Armado de la maqueta y circuito | Perforación lateral del tarro de 1 galón con broca de 7/8" e instalación del sensor de nivel de agua. Ampliación del orificio inferior con la misma broca para que calce el embudo con su empaque. Compra de reductor de 7/8" a 1" (1 000 CRC). Armado del circuito con pantalla LCD, sensor de humedad y ESP32. La electroválvula funciona a presión por tanto se comprará una electroválvula que funcione con gravedad y sin presión. | 1 000 |
| 28/11/2026 | Comprá de electroválvula | Se compra la electroválvula que funciona sin presión en microJPM. |11 135 |
| 29/11/2026 | Realización de código con el sensor de húmedad y el convertidor analógico a digital ADS1015. |
| 30/11/2026 | Se ejecuta la primera prueba con agua con la válvula que funciona con baja presión. |
| 02/12/2026 | Se soldan cables más largos al sensor de nivel de agua, a la válvula solenoide y al enchufe de 120 V. |
| 03/12/2026 | Se compró un módulo de relé ya que el ESP32 por si soĺo no puede energizar la bobina. Se realizó el código WiFi_MQTT de prueba que realiza la conexión a internet y a thingsboard y además es resiliente a la desconexión del WiFi. Se intentó cambiar el LCD por uno de 3.3 V porque el de 5 V cuesta leer los números. Se terminaron de soldar el sensor de humedad con el convertidor analógico digital (ADS1015) y una fuente de celular de 5 V. | 2500 |
| 05/12/2026 | Se realizó la prueba funcional del circuito haciendo uso de cuatro tareas corriendo en main.iso |
| 06/12/2026 | Se realizó la parametrización del sensor. Se añadieron las reglas de alerta en thingsboard.cloud |

**Total de gastos registrados:** 

---

## Notas técnicas

- **Sensor de humedad:** el YL-69 se conecta a la entrada A0 del ADS1015, y el ADS1015 se comunica con el ESP32 por I2C (SDA en GPIO 21, SCL en GPIO 22).
- **Pantalla LCD:** comparte el bus I2C con el ADS1015. La dirección debe confirmarse con un escáner I2C antes de la prueba de software.
- **Prueba de concurrencia:** se evaluará el acceso compartido al bus I2C con FreeRTOS, comparando un mutex con un semáforo binario.
- **Pendiente:** integración de la electroválvula y del sensor de nivel de agua con el sistema de control.

---

## Próximos pasos

1. Correr la prueba de concurrencia del bus I2C y registrar resultados (`misses`, `maxWait`).
2. Calibrar el sensor de humedad (valor en aire seco y en suelo húmedo).
3. Integrar el sensor de nivel de agua y la electroválvula con su driver (MOSFET o relé) y fuente independiente.
4. Ensamblar la maqueta final y validar el sistema completo.

---

*Bitácora elaborada a partir de los registros del responsable del proyecto.*
