#ifndef _SENSOR_DRIVER_H_
#define _SENSOR_DRIVER_H_

#include "actuator_motor/DEV_Config.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Estructura para datos del sensor DHT22
 */
typedef struct {
    float temperature;    // Temperatura en Celsius
    float humidity;       // Humedad relativa en %
    uint8_t valid;        // 1 si los datos son válidos, 0 si hay error
} DHT22Data;

/**
 * Estructura para datos del sensor BH1750
 */
typedef struct {
    float lux;           // Luminosidad en lux
    uint8_t valid;       // 1 si los datos son válidos, 0 si hay error
} BH1750Data;

// Direcciones I2C válidas del BH1750
#define BH1750_ADDR_LOW  0x23  // ADDR a GND
#define BH1750_ADDR_HIGH 0x5C  // ADDR a VCC

/**
 * Inicializa el sensor DHT22
 * @param data_pin Pin GPIO donde está conectado el sensor
 * @return 0 si la inicialización es exitosa, -1 si hay error
 */
int DHT22_Init(UWORD data_pin);

/**
 * Lee datos del sensor DHT22
 * @param data_pin Pin GPIO del sensor
 * @param data Puntero a estructura donde se guardarán los datos
 * @return 0 si la lectura es exitosa, -1 si hay error
 */
int DHT22_Read(UWORD data_pin, DHT22Data* data);

/**
 * Inicializa el sensor BH1750 por I2C
 * @param i2c_addr Dirección I2C del sensor (típicamente 0x23 o 0x5C)
 * @return 0 si la inicialización es exitosa, -1 si hay error
 */
int BH1750_Init(uint8_t i2c_addr);

/**
 * Lee datos del sensor BH1750
 * @param i2c_addr Dirección I2C del sensor
 * @param data Puntero a estructura donde se guardarán los datos
 * @return 0 si la lectura es exitosa, -1 si hay error
 */
int BH1750_Read(uint8_t i2c_addr, BH1750Data* data);

/**
 * Configura el modo de medición del BH1750
 * @param i2c_addr Dirección I2C del sensor
 * @param mode Modo de medición (0x10=1lx, 0x11=0.5lx, 0x13=4lx)
 * @return 0 si la configuración es exitosa, -1 si hay error
 */
int BH1750_SetMode(uint8_t i2c_addr, uint8_t mode);

/**
 * Libera recursos de los sensores
 */
void Sensors_Cleanup(void);

#ifdef __cplusplus
}
#endif

#endif /* _SENSOR_DRIVER_H_ */
