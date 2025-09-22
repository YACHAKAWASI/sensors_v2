# sensors_v1

Paquete C/ROS 2 para leer sensores DHT22 (temperatura/humedad) y BH1750 (luminosidad) en Raspberry Pi 5B. Expone una librería compartida con utilidades de GPIO/I2C y un nodo ROS 2 para publicar datos de sensores.

## Requisitos
- ROS 2 Jazzy (Ubuntu 24.04) con `ament_cmake`.
- Raspberry Pi 5B con acceso a GPIO e I2C.
- Backend de GPIO: libgpiod (por defecto en este paquete). No se usa WiringPi en Pi 5/Ubuntu 24.04.
- Compilador compatible con C99 y C++14.
- Sensores DHT22 y BH1750 conectados según la configuración.

## Estructura
- `include/actuator_motor/` headers públicos (`DEV_Config.h`, `sensor_driver.h`, `pins.h`).
- `src/DEV_Config.c` utilidades de GPIO/I2C/tiempos basadas en libgpiod.
- `src/sensor_driver.c` funciones para DHT22 y BH1750.
- `src/test_sensors.c` ejecutable de prueba.
- `src/sensor_node.cpp` nodo ROS 2.
- `CMakeLists.txt` configuración con `ament_cmake`.
- `package.xml` metadatos del paquete.

## Selección de backend
Las definiciones en CMake activan libgpiod e I2C por defecto:
- `USE_WIRINGPI_LIB=0`
- `USE_GPIOD_LIB=1`
- `USE_I2CDEV_LIB=1`
- `USE_SPIDEV_LIB=0`

El proyecto usa GPIO para DHT22 e I2C para BH1750, ambos soportados nativamente.

## Instalación de dependencias del sistema
```bash
# Ubuntu Server 24.04 (Noble) en Raspberry Pi
sudo apt update
# ROS 2 Jazzy (desktop o base, según tu preferencia)
sudo apt install -y ros-jazzy-ros-base \
  build-essential cmake git \
  libgpiod-dev libgpiod2
```

## Compilación
```bash
# Activa tu entorno ROS 2 Jazzy
source /opt/ros/jazzy/setup.bash

# En la raíz del workspace (donde está src/ o scr/ según tu estructura)
colcon build

# Opcional: cambiar flags (ejemplo: desactivar I2C)
colcon build --cmake-args -DUSE_I2CDEV_LIB=0
```

## Ejecución del ejemplo
```bash
source install/setup.bash
ros2 run sensors_v1 test_sensors
```
Secuencia: inicializa módulo → configura sensores → lee datos cada 2 segundos durante 30 segundos.

## Nodo ROS 2
```bash
source install/setup.bash
ros2 run sensors_v1 sensor_node
```

## Configuración de sensores
Ajusta `include/actuator_motor/pins.h` para tu cableado:
- `DHT22_DATA_PIN` (GPIO 18 por defecto)
- BH1750 usa I2C (dirección 0x23 por defecto)

### Conexiones recomendadas:
**DHT22:**
- VCC → 3.3V (Pin 1 o 17)
- GND → GND (Pin 6, 9, 14, 20, 25, 30, 34, 39)
- DATA → GPIO 18 (Pin 12)

**BH1750:**
- VCC → 3.3V (Pin 1 o 17)
- GND → GND (Pin 6, 9, 14, 20, 25, 30, 34, 39)
- SDA → GPIO 2 (Pin 3)
- SCL → GPIO 3 (Pin 5)
- ADDR → GND (para dirección 0x23)

## Permisos y grupos (libgpiod)
En Ubuntu 24.04 los GPIO e I2C se exponen vía `gpiochip*` y grupo `gpio`:
```bash
# Añade tu usuario al grupo gpio y reinicia sesión
sudo usermod -aG gpio $USER
# O ejecuta con sudo si es solo para probar
sudo -E ros2 run sensors_v1 test_sensors
```
Si ves errores de permisos al abrir el chip GPIO, verifica `/dev/gpiochip*` y pertenencia al grupo.

## Topics ROS 2 publicados
El nodo `sensor_node` publica los siguientes topics:
- `/temperature` (sensor_msgs/Temperature) - Temperatura del DHT22
- `/humidity` (sensor_msgs/RelativeHumidity) - Humedad del DHT22  
- `/illuminance` (sensor_msgs/Illuminance) - Luminosidad del BH1750

### Parámetros configurables:
- `dht22_pin` (int): Pin GPIO del DHT22 (default: 18)
- `bh1750_addr` (int): Dirección I2C del BH1750 (default: 0x23)
- `read_interval_ms` (int): Intervalo entre lecturas en ms (default: 2000)
- `enable_dht22` (bool): Habilitar DHT22 (default: true)
- `enable_bh1750` (bool): Habilitar BH1750 (default: true)

## Notas
- Comprueba distro activa: `echo $ROS_DISTRO` (debería ser `jazzy`).
- WiringPi está descontinuado y no se soporta en Raspberry Pi 5/Ubuntu 24.04.
- El DHT22 requiere intervalos mínimos de 2 segundos entre lecturas.
- El BH1750 soporta diferentes modos de resolución (configurable en código).
- GPIOs evitados según restricciones: 5, 6, 13, 16, 19, 20, 21, 23, 24, 25, 26, 27.

## Licencia
Define la licencia en `package.xml` y aquí.
