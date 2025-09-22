#include "actuator_motor/sensor_driver.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <math.h>
#include <time.h>

// ================================================================
//  SENSOR DHT22 (Temperatura y Humedad)
// ================================================================

#define DHT22_TIMEOUT_US 100000  // Timeout en microsegundos
#define DHT22_READ_INTERVAL_MS 2000  // Intervalo mínimo entre lecturas

static uint32_t last_read_time = 0; // ms desde CLOCK_MONOTONIC

/**
 * Función para leer un bit del DHT22
 */
static int read_dht22_bit(UWORD data_pin) {
    // Esperar el pulso de inicio (bajo)
    uint32_t timeout = 0;
    while (DEV_Digital_Read(data_pin) == 0 && timeout < DHT22_TIMEOUT_US) {
        usleep(1);
        timeout++;
    }
    
    if (timeout >= DHT22_TIMEOUT_US) return -1;
    
    // Medir duración del pulso alto
    timeout = 0;
    while (DEV_Digital_Read(data_pin) == 1 && timeout < DHT22_TIMEOUT_US) {
        usleep(1);
        timeout++;
    }
    
    if (timeout >= DHT22_TIMEOUT_US) return -1;
    
    // Si el pulso dura más de 40us, es un '1', si no es un '0'
    return (timeout > 40) ? 1 : 0;
}

int DHT22_Init(UWORD data_pin) {
    // Configurar pin como salida
    DEV_GPIO_Mode(data_pin, 1);
    DEV_Digital_Write(data_pin, 1);
    usleep(500000); // Esperar 500ms para estabilización
    return 0;
}

int DHT22_Read(UWORD data_pin, DHT22Data* data) {
    if (data == NULL) return -1;
    
    // Verificar intervalo mínimo entre lecturas usando reloj monotónico
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    uint32_t current_time = (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
    if (current_time - last_read_time < DHT22_READ_INTERVAL_MS) {
        return -1;
    }
    
    uint8_t bits[40] = {0};
    uint8_t checksum = 0;
    
    // Iniciar comunicación
    DEV_GPIO_Mode(data_pin, 1);
    DEV_Digital_Write(data_pin, 0);
    usleep(18000); // Señal de inicio: 18ms bajo
    DEV_Digital_Write(data_pin, 1);
    usleep(30);    // 30us alto
    
    // Cambiar a entrada
    DEV_GPIO_Mode(data_pin, 0);
    
    // Esperar respuesta del sensor
    uint32_t timeout = 0;
    while (DEV_Digital_Read(data_pin) == 1 && timeout < DHT22_TIMEOUT_US) {
        usleep(1);
        timeout++;
    }
    
    if (timeout >= DHT22_TIMEOUT_US) {
        DEV_GPIO_Mode(data_pin, 1);
        DEV_Digital_Write(data_pin, 1);
        return -1;
    }
    
    // Esperar el pulso de respuesta (bajo)
    timeout = 0;
    while (DEV_Digital_Read(data_pin) == 0 && timeout < DHT22_TIMEOUT_US) {
        usleep(1);
        timeout++;
    }
    
    // Esperar el pulso alto de respuesta
    timeout = 0;
    while (DEV_Digital_Read(data_pin) == 1 && timeout < DHT22_TIMEOUT_US) {
        usleep(1);
        timeout++;
    }
    
    // Leer 40 bits de datos
    for (int i = 0; i < 40; i++) {
        int bit = read_dht22_bit(data_pin);
        if (bit < 0) {
            DEV_GPIO_Mode(data_pin, 1);
            DEV_Digital_Write(data_pin, 1);
            return -1;
        }
        bits[i] = bit;
    }
    
    // Volver a configurar como salida
    DEV_GPIO_Mode(data_pin, 1);
    DEV_Digital_Write(data_pin, 1);
    
    // Procesar datos
    uint8_t humidity_high = 0, humidity_low = 0;
    uint8_t temp_high = 0, temp_low = 0;
    uint8_t checksum_received = 0;
    
    // Humedad (16 bits)
    for (int i = 0; i < 8; i++) {
        humidity_high |= (bits[i] << (7-i));
    }
    for (int i = 8; i < 16; i++) {
        humidity_low |= (bits[i] << (15-i));
    }
    
    // Temperatura (16 bits)
    for (int i = 16; i < 24; i++) {
        temp_high |= (bits[i] << (23-i));
    }
    for (int i = 24; i < 32; i++) {
        temp_low |= (bits[i] << (31-i));
    }
    
    // Checksum (8 bits)
    for (int i = 32; i < 40; i++) {
        checksum_received |= (bits[i] << (39-i));
    }
    
    // Verificar checksum
    checksum = humidity_high + humidity_low + temp_high + temp_low;
    if (checksum != checksum_received) {
        return -1;
    }
    
    // Convertir a valores reales
    uint16_t humidity_raw = (humidity_high << 8) | humidity_low;
    uint16_t temp_raw = (temp_high << 8) | temp_low;
    
    data->humidity = humidity_raw / 10.0f;
    data->temperature = temp_raw / 10.0f;
    
    // Verificar bit de signo de temperatura
    if (temp_high & 0x80) {
        data->temperature = -data->temperature;
    }
    
    data->valid = 1;
    last_read_time = current_time;
    
    return 0;
}

// ================================================================
//  SENSOR BH1750 (Luminosidad)
// ================================================================

#define BH1750_ADDR_LOW  0x23  // ADDR pin conectado a GND
#define BH1750_ADDR_HIGH 0x5C  // ADDR pin conectado a VCC
#define BH1750_DEFAULT_ADDR BH1750_ADDR_LOW

// Comandos BH1750
#define BH1750_POWER_DOWN    0x00
#define BH1750_POWER_ON      0x01
#define BH1750_RESET         0x07
#define BH1750_CONTINUOUS_HIGH_RES_MODE  0x10  // 1 lux resolution
#define BH1750_CONTINUOUS_HIGH_RES_MODE2 0x11  // 0.5 lux resolution
#define BH1750_CONTINUOUS_LOW_RES_MODE   0x13  // 4 lux resolution
#define BH1750_ONE_TIME_HIGH_RES_MODE    0x20
#define BH1750_ONE_TIME_HIGH_RES_MODE2   0x21
#define BH1750_ONE_TIME_LOW_RES_MODE     0x23

static uint8_t bh1750_initialized = 0;
static uint8_t bh1750_current_addr = 0;

int BH1750_Init(uint8_t i2c_addr) {
    if (i2c_addr != BH1750_ADDR_LOW && i2c_addr != BH1750_ADDR_HIGH) {
        return -1;
    }
    
    DEV_I2C_Init(i2c_addr);
    bh1750_current_addr = i2c_addr;
    
    // Power on
    I2C_Write_Byte(BH1750_POWER_ON, 0);
    usleep(10000); // 10ms
    
    // Reset
    I2C_Write_Byte(BH1750_RESET, 0);
    usleep(10000); // 10ms
    
    // Configurar modo de medición continua de alta resolución
    I2C_Write_Byte(BH1750_CONTINUOUS_HIGH_RES_MODE, 0);
    usleep(180000); // 180ms para primera medición
    
    bh1750_initialized = 1;
    return 0;
}

int BH1750_SetMode(uint8_t i2c_addr, uint8_t mode) {
    if (!bh1750_initialized || i2c_addr != bh1750_current_addr) {
        return -1;
    }
    
    I2C_Write_Byte(mode, 0);
    
    // Tiempo de espera según el modo
    switch (mode) {
        case BH1750_CONTINUOUS_HIGH_RES_MODE:
        case BH1750_ONE_TIME_HIGH_RES_MODE:
            usleep(180000); // 180ms
            break;
        case BH1750_CONTINUOUS_HIGH_RES_MODE2:
        case BH1750_ONE_TIME_HIGH_RES_MODE2:
            usleep(180000); // 180ms
            break;
        case BH1750_CONTINUOUS_LOW_RES_MODE:
        case BH1750_ONE_TIME_LOW_RES_MODE:
            usleep(24000); // 24ms
            break;
        default:
            return -1;
    }
    
    return 0;
}

int BH1750_Read(uint8_t i2c_addr, BH1750Data* data) {
    if (data == NULL || !bh1750_initialized || i2c_addr != bh1750_current_addr) {
        return -1;
    }
    
    // Leer 2 bytes del sensor
    uint8_t high_byte = (uint8_t)I2C_Read_Byte(0);
    if (high_byte == 0xFF) return -1; // Error en lectura
    
    uint8_t low_byte = (uint8_t)I2C_Read_Byte(0);
    if (low_byte == 0xFF) return -1; // Error en lectura
    
    // Combinar bytes y convertir a lux
    uint16_t raw_value = (high_byte << 8) | low_byte;
    data->lux = raw_value / 1.2f; // Factor de conversión para resolución 1 lux
    data->valid = 1;
    
    return 0;
}

void Sensors_Cleanup(void) {
    if (bh1750_initialized) {
        // Power down BH1750
        I2C_Write_Byte(BH1750_POWER_DOWN, 0);
        bh1750_initialized = 0;
    }
}
