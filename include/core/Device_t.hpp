/**
 * @file Device_t.hpp
 * @brief Clase principal del dispositivo que controla la visión y hardware.
 *
 * @details Versión mínima y autocompilable. Define todos los tipos necesarios
 * inline para evitar conflictos de includes con engine/ComponentDetector.hpp, etc.
 *
 * @author Proyecto BASIC (Raspberry Pi)
 * @version 1.2.0
 */

#ifndef DEVICE_T_HPP
#define DEVICE_T_HPP

// La biblioteca OLED define una macro global "swap(a,b)" (en
// SSD1306_OLED_graphics.hpp) que interfiere con std::swap de la STL. Para
// evitarlo incluimos primero las cabeceras de la STL y, tras los includes de
// la librería OLED, anulamos dicha macro con #undef swap.
#include <memory>
#include <cstdint>
#include <string>
#include <vector>
#include <cmath>

// Definición propia completa de DetectionResult para evitar dependencias
// circulares con engine/ComponentDetector.hpp.
struct DetectionResult {
    bool found = false;        ///< Si se encontró un componente
    float center_x = 0.0f;   ///< Centro X del componente
    float center_y = 0.0f;   ///< Centro Y del componente
    float angle = 0.0f;        ///< Ángulo de orientación en grados
};

// Forward declarations mínimas
class VisionProcessor;
class MotionCommander;

// Incluye la cabecera de la pantalla OLED (SSD1306), que usa la capa I2C Linux.
#include "SSD1306_OLED.hpp"

// Anula la macro swap definida por la librería OLED para no romper std::swap.
#ifdef swap
#undef swap
#endif

/**
 * @namespace Device
 * @brief Espacio de nombres que agrupa los componentes de alto nivel del dispositivo.
 */
namespace Device {

/**
 * @struct TriggerState
 * @brief Estado del pin de trigger.
 */
struct TriggerState {
    bool active = false;  ///< Si el trigger está activo (flanco ascendente)
    int pin = 0;          ///< Pin GPIO del trigger
};

/**
 * @struct HardwareConfig
 * @brief Configuración de pines hardware.
 */
struct HardwareConfig {
    int triggerPin = 17;      ///< Pin GPIO para señal de trigger (entrada)
    int stepPin = 22;         ///< Pin GPIO para pulsos de paso (salida)
    int dirPin = 23;          ///< Pin GPIO para dirección de giro (salida)
    int spiBus = 0;           ///< Bus SPI
    int spiDevice = 0;        ///< Dispositivo SPI
    int spiSpeed = 1000000;   ///< Velocidad SPI en Hz
};

/**
 * @class Device_t
 * @brief Encapsula el ciclo de vida y funcionamiento del dispositivo pick-and-place.
 *
 * Versión mínima: todos los tipos se definen en el header para evitar
 * conflictos de includes. La funcionalidad completa se implementaría
 * llamando a ComponentDetector::detect() y MotionCommander::sendCommand().
 */
class Device_t {
public:
    /** @brief Ancho del display en píxeles. */
    static constexpr int16_t OLED_WIDTH = 128;
    /** @brief Alto del display en píxeles. */
    static constexpr int16_t OLED_HEIGHT = 64;

    /**
     * @brief Constructor de la clase.
     * @details Inicializa los componentes con configuraciones por defecto.
     */
    Device_t();

    /**
     * @brief Destructor de la clase.
     * @details Libera recursos y cierra la conexión I2C/OLED.
     */
    ~Device_t();

    // Elimina copia y asignación para evitar dobles liberaciones.
    Device_t(const Device_t&) = delete;
    Device_t& operator=(const Device_t&) = delete;

    /**
     * @brief Ejecuta el bucle principal del dispositivo.
     * @param showVersion Si es true, solo muestra la versión y termina.
     * @return Código de salida (0 = éxito).
     */
    int run(bool showVersion = false);

    /**
     * @brief Configurar la hardware con pins personalizados.
     * @param config Estructura con la configuración de pines GPIO/SPI.
     */
    void setHardwareConfig(const HardwareConfig& config);

    /**
     * @brief Obtener la configuración actual de hardware.
     * @return Estructura con la configuración de pines.
     */
    HardwareConfig getHardwareConfig() const;

    /**
     * @brief Enciende toda la pantalla (vacía en blanco).
     * @details Útil para validar visualmente que el display muestra contenido
     * (patrón inconfundible de pantalla completa). Mantiene la imagen visible
     * unos segundos antes de salir.
     * @return Código de salida (0 = éxito).
     */
    int fillWhite();

private:
    /** @brief Configuración de pines hardware. */
    HardwareConfig hwConfig_;

    /** @brief Puntero al procesador de visión (puntero crudo). */
    class VisionProcessor* visionProcessor_ = nullptr;

    /** @brief Resultado de la última detección de componente. */
    DetectionResult detectionResult_;

    /** @brief Puntero al comandante de movimiento (puntero crudo). */
    class MotionCommander* motionCommander_ = nullptr;

    /** @brief Estado actual del trigger. */
    TriggerState triggerState_;

    /** @brief Configuración por defecto de pines. */
    void loadDefaultConfig();

    /** @brief Procesar un frame capturado: detectar componente y calcular ángulo. */
    void processFrame();

    /** @brief Enviar comando de corrección basándose en el ángulo detectado. */
    void sendCorrectionCommand();

    /** @brief Mostrar estado en consola y/OLED. */
    void displayStatus();
};

} // namespace Device

#endif // DEVICE_T_HPP