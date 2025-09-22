#include "sensors_v2/DEV_Config.h"
#include "sensors_v2/sensor_driver.h"
#include "sensors_v2/pins.h"
#include <stdio.h>
#include <unistd.h>

int main() {
  printf("=== Test de Sensores DHT22 y BH1750 ===\n");
  
  // Inicializar módulo de hardware
  if (DEV_ModuleInit() != 0) {
    printf("ERROR: No se pudo inicializar el módulo de hardware\n");
    return 1;
  }
  printf("Hardware inicializado correctamente\n");

  // Inicializar DHT22
  printf("\n--- Inicializando DHT22 ---\n");
  if (DHT22_Init(DHT22_DATA_PIN) != 0) {
    printf("ERROR: No se pudo inicializar DHT22 en pin %d\n", DHT22_DATA_PIN);
  } else {
    printf("DHT22 inicializado en pin %d\n", DHT22_DATA_PIN);
  }

  // Inicializar BH1750
  printf("\n--- Inicializando BH1750 ---\n");
  if (BH1750_Init(BH1750_ADDR_LOW) != 0) {
    printf("ERROR: No se pudo inicializar BH1750 en dirección 0x%02X\n", BH1750_ADDR_LOW);
  } else {
    printf("BH1750 inicializado en dirección I2C 0x%02X\n", BH1750_ADDR_LOW);
  }

  // Realizar lecturas durante 30 segundos
  printf("\n--- Iniciando lecturas (30 segundos) ---\n");
  printf("Presiona Ctrl+C para salir antes\n\n");

  for (int i = 0; i < 15; i++) { // 15 iteraciones * 2 segundos = 30 segundos
    printf("Lectura #%d:\n", i + 1);

    // Leer DHT22
    DHT22Data dht_data;
    if (DHT22_Read(DHT22_DATA_PIN, &dht_data) == 0 && dht_data.valid) {
      printf("  DHT22 - Temperatura: %.1f°C, Humedad: %.1f%%\n", 
             dht_data.temperature, dht_data.humidity);
    } else {
      printf("  DHT22 - Error en la lectura\n");
    }

    // Leer BH1750
    BH1750Data bh_data;
    if (BH1750_Read(BH1750_ADDR_LOW, &bh_data) == 0 && bh_data.valid) {
      printf("  BH1750 - Luminosidad: %.1f lux\n", bh_data.lux);
    } else {
      printf("  BH1750 - Error en la lectura\n");
    }

    printf("\n");

    // Esperar 2 segundos antes de la siguiente lectura
    if (i < 14) { // No esperar en la última iteración
      sleep(2);
    }
  }

  printf("--- Test completado ---\n");

  // Limpiar recursos
  Sensors_Cleanup();
  DEV_ModuleExit();

  // Prueba UART (opcional): leer una línea si hay datos
  if (DEV_UART_Open("/dev/ttyAMA0", 115200) == 0) {
    char buf[64];
    int n = DEV_UART_ReadLine(buf, sizeof(buf), 100);
    if (n > 0) {
      printf("UART línea: %s\n", buf);
    }
    DEV_UART_Close();
  }

  printf("Recursos liberados. Saliendo...\n");
  return 0;
}
