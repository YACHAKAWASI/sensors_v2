#ifndef _ACTUATOR_MOTOR_PINS_H_
#define _ACTUATOR_MOTOR_PINS_H_

/* Numeración BCM para Raspberry Pi 5B */

/* Sensores DHT22 (Temperatura y Humedad) */
#define DHT22_DATA_PIN 18  // GPIO 18 (PIN 12) - Sensor DHT22

/* Sensor BH1750 (Luminosidad) - I2C */
// No necesita pines GPIO específicos, usa I2C (SDA=2, SCL=3)

/* UART para ESP32 (HD38) */
// Conexión recomendada: RPi UART0 (GPIO14 TX, GPIO15 RX)
// Asegura nivel 3.3V y GND común.

/* GPIOs evitados según restricciones:
 * 5, 6, 13, 16, 19, 20, 21, 23, 24, 25, 26, 27
 */

#endif /* _ACTUATOR_MOTOR_PINS_H_ */


