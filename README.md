# IoT industrial con ESP32 y MQTT

Dos programas para ESP32 que publican datos en un broker MQTT.

- `factory_monitor/`: velocidad y presión simuladas con potenciómetros, producción con LDR, paro de emergencia, alarma sonora y órdenes remotas (`START`, `STOP`, `RESET`, `ALARMA_ON`, `ALARMA_OFF`).
- `dht11_mqtt/`: temperatura y humedad de un DHT11 cada 5 segundos.

**Configuración:** copia `secrets.example.h` como `secrets.h` en cada carpeta y escribe los datos de tu red. `secrets.h` no se sube.

**Seguridad:** usa el broker público `broker.hivemq.com` sin autenticación. Cualquiera puede leer los datos y enviar órdenes; sirve solo para prácticas. En esta copia no se volvió a compilar.

## English summary

Two ESP32 sketches that publish sensor data over MQTT: a small factory simulator with emergency stop and remote commands, and a DHT11 node. Copy `secrets.example.h` to `secrets.h` first. The public broker has no authentication, so use it for practice only.
