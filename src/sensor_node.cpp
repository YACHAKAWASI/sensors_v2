#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/temperature.hpp>
#include <sensor_msgs/msg/relative_humidity.hpp>
#include <sensor_msgs/msg/illuminance.hpp>
#include <std_msgs/msg/float64.hpp>
#include <chrono>

extern "C" {
  #include "sensors_v2/DEV_Config.h"
  #include "sensors_v2/sensor_driver.h"
  #include "sensors_v2/pins.h"
}

class SensorNode : public rclcpp::Node {
public:
  SensorNode()
  : Node("sensor_node"),
    dht22_pin_(DHT22_DATA_PIN),
    bh1750_addr_(BH1750_ADDR_LOW),
    read_interval_ms_(2000)
  {
    // Parámetros configurables
    declare_parameter<int>("dht22_pin", DHT22_DATA_PIN);
    declare_parameter<int>("bh1750_addr", BH1750_ADDR_LOW);
    declare_parameter<int>("read_interval_ms", 2000);
    declare_parameter<bool>("enable_dht22", true);
    declare_parameter<bool>("enable_bh1750", true);
    declare_parameter<bool>("enable_hd38", true);
    declare_parameter<std::string>("uart_device", "/dev/ttyAMA0");
    declare_parameter<int>("uart_baudrate", 115200);

    get_parameter("dht22_pin", dht22_pin_);
    get_parameter("bh1750_addr", bh1750_addr_);
    get_parameter("read_interval_ms", read_interval_ms_);
    get_parameter("enable_dht22", enable_dht22_);
    get_parameter("enable_bh1750", enable_bh1750_);
    get_parameter("enable_hd38", enable_hd38_);
    get_parameter("uart_device", uart_device_);
    get_parameter("uart_baudrate", uart_baudrate_);

    // Validar parámetros
    if (read_interval_ms_ < 1000) read_interval_ms_ = 1000; // Mínimo 1 segundo
    if (read_interval_ms_ > 60000) read_interval_ms_ = 60000; // Máximo 1 minuto

    // Inicializar hardware
    if (DEV_ModuleInit() != 0) {
      RCLCPP_FATAL(get_logger(), "DEV_ModuleInit() falló");
      throw std::runtime_error("Hardware initialization failed");
    }

    // Inicializar sensores
    if (enable_dht22_) {
      if (DHT22_Init(dht22_pin_) != 0) {
        RCLCPP_ERROR(get_logger(), "Error inicializando DHT22 en pin %d", dht22_pin_);
        enable_dht22_ = false;
      } else {
        RCLCPP_INFO(get_logger(), "DHT22 inicializado en pin %d", dht22_pin_);
      }
    }

    // Inicializar UART para HD38
    if (enable_hd38_) {
      if (DEV_UART_Open(uart_device_.c_str(), uart_baudrate_) != 0) {
        RCLCPP_ERROR(get_logger(), "No se pudo abrir UART %s", uart_device_.c_str());
        enable_hd38_ = false;
      } else {
        RCLCPP_INFO(get_logger(), "UART abierto en %s @ %d", uart_device_.c_str(), uart_baudrate_);
      }
    }

    if (enable_bh1750_) {
      if (BH1750_Init(bh1750_addr_) != 0) {
        RCLCPP_ERROR(get_logger(), "Error inicializando BH1750 en dirección 0x%02X", bh1750_addr_);
        enable_bh1750_ = false;
      } else {
        RCLCPP_INFO(get_logger(), "BH1750 inicializado en dirección 0x%02X", bh1750_addr_);
      }
    }
    if (enable_hd38_) {
      hd38_pub_ = create_publisher<std_msgs::msg::Float64>(
        "hd38_value", rclcpp::QoS(10));
    }

    // Crear publishers
    if (enable_dht22_) {
      temp_pub_ = create_publisher<sensor_msgs::msg::Temperature>(
        "temperature", rclcpp::QoS(10));
      humidity_pub_ = create_publisher<sensor_msgs::msg::RelativeHumidity>(
        "humidity", rclcpp::QoS(10));
    }

    if (enable_bh1750_) {
      illuminance_pub_ = create_publisher<sensor_msgs::msg::Illuminance>(
        "illuminance", rclcpp::QoS(10));
    }

    // Crear timer para lectura periódica
    timer_ = create_wall_timer(
      std::chrono::milliseconds(read_interval_ms_),
      [this]() { readAndPublishSensors(); });

    RCLCPP_INFO(get_logger(), "SensorNode iniciado - Intervalo de lectura: %d ms", read_interval_ms_);
  }

  ~SensorNode() override {
    Sensors_Cleanup();
    DEV_ModuleExit();
  }

private:
  void readAndPublishSensors() {
    auto now = get_clock()->now();

    // Leer DHT22 (Temperatura y Humedad)
    if (enable_dht22_) {
      DHT22Data dht_data;
      if (DHT22_Read(dht22_pin_, &dht_data) == 0 && dht_data.valid) {
        // Publicar temperatura
        auto temp_msg = sensor_msgs::msg::Temperature();
        temp_msg.header.stamp = now;
        temp_msg.header.frame_id = "dht22_sensor";
        temp_msg.temperature = dht_data.temperature;
        temp_msg.variance = 0.0; // Sin información de varianza
        temp_pub_->publish(temp_msg);

        // Publicar humedad
        auto humidity_msg = sensor_msgs::msg::RelativeHumidity();
        humidity_msg.header.stamp = now;
        humidity_msg.header.frame_id = "dht22_sensor";
        humidity_msg.relative_humidity = dht_data.humidity / 100.0; // Convertir % a fracción
        humidity_msg.variance = 0.0; // Sin información de varianza
        humidity_pub_->publish(humidity_msg);

        RCLCPP_DEBUG(get_logger(), "DHT22 - Temp: %.1f°C, Humedad: %.1f%%", 
                     dht_data.temperature, dht_data.humidity);
      } else {
        RCLCPP_WARN(get_logger(), "Error leyendo DHT22");
      }
    }

    // Leer BH1750 (Luminosidad)
    if (enable_bh1750_) {
      BH1750Data bh_data;
      if (BH1750_Read(bh1750_addr_, &bh_data) == 0 && bh_data.valid) {
        auto illuminance_msg = sensor_msgs::msg::Illuminance();
        illuminance_msg.header.stamp = now;
        illuminance_msg.header.frame_id = "bh1750_sensor";
        illuminance_msg.illuminance = bh_data.lux;
        illuminance_msg.variance = 0.0; // Sin información de varianza
        illuminance_pub_->publish(illuminance_msg);

        RCLCPP_DEBUG(get_logger(), "BH1750 - Luminosidad: %.1f lux", bh_data.lux);
      } else {
        RCLCPP_WARN(get_logger(), "Error leyendo BH1750");
      }
    }

    // Leer HD38 desde UART (ESP32 envía una línea con un número)
    if (enable_hd38_) {
      char line[64];
      int n = DEV_UART_ReadLine(line, sizeof(line), 50);
      if (n > 0) {
        char *endptr = nullptr;
        double value = strtod(line, &endptr);
        if (endptr != line) {
          std_msgs::msg::Float64 msg;
          msg.data = value;
          hd38_pub_->publish(msg);
          RCLCPP_DEBUG(get_logger(), "HD38: %.3f", value);
        }
      }
    }
  }

  // Parámetros
  int dht22_pin_;
  uint8_t bh1750_addr_;
  int read_interval_ms_;
  bool enable_dht22_;
  bool enable_bh1750_;
  bool enable_hd38_;
  std::string uart_device_;
  int uart_baudrate_;

  // Publishers
  rclcpp::Publisher<sensor_msgs::msg::Temperature>::SharedPtr temp_pub_;
  rclcpp::Publisher<sensor_msgs::msg::RelativeHumidity>::SharedPtr humidity_pub_;
  rclcpp::Publisher<sensor_msgs::msg::Illuminance>::SharedPtr illuminance_pub_;
  rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr hd38_pub_;

  // Timer
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<SensorNode>());
  rclcpp::shutdown();
  return 0;
}
