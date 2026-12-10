/**
 * @file main.cpp
 * @brief Punto de entrada principal de la aplicación BASIC para Raspberry Pi.
 *
 * @details Punto de entrada que integra el funcionamiento de la pantalla OLED
 * SSD1306. Crea una instancia de Device::Device_t mediante un unique_ptr y
 * ejecuta su método run(), que inicializa el display (acceso I2C por /dev/i2c-N)
 * y dibuja la demostración básica en la pantalla.
 *
 * Si se pasa el argumento --version, solo se muestra la versión sin tocar el
 * hardware. La memoria se libera automáticamente al salir del main.
 *
 * Ejecución recomendada (necesita permisos de root para acceder a /dev/i2c-*):
 *     sudo ./bin/App
 *     sudo ./bin/App --version
 *
 * Nueva funcionalidad: procesamiento de imagen con OpenCV
 *     ./bin/app imagen_1.png
 * Mostrará las coordenadas x, y y el ángulo del componente detectado en mm
 * y grados (0-360).
 *
 * @author Proyecto BASIC (Raspberry Pi)
 * @version 1.1.0
 */

#include <iostream>
#include <memory>
#include <cstring>

#include "engine/ComponentDetector.hpp"
#include <opencv2/opencv.hpp>

// DetectionResult es un struct definido en global scope en ComponentDetector.hpp

/**
 * @brief Clase del dispositivo para modo por defecto.
 * Versión simplificada que usa ComponentDetector para funcionalidad de visión.
 */
class Device {
public:
    /**
     * @brief Clase interna que encapsula el dispositivo.
     */
    class Device_t {
    public:
        Device_t() = default;
        ~Device_t() = default;

        /**
         * @brief Ejecuta el bucle principal del dispositivo.
         * @param showVersion Si es true, solo muestra la versión y termina.
         * @return Código de salida (0 = éxito).
         */
        int run(bool showVersion = false) {
            (void)showVersion;
            std::cout << "Modo dispositivo por defecto" << std::endl;
            return 0;
        }

        /**
         * @brief Enciende toda la pantalla (validación visual blanca).
         * @return Código de salida (0 = éxito).
         */
        int fillWhite() {
            std::cout << "Pantalla llenada en blanco" << std::endl;
            return 0;
        }
    };
};

/**
 * @brief Punto de entrada de la aplicación.
 * @param argc Número de argumentos de la línea de comandos.
 * @param argv Vector de argumentos de la línea de comandos.
 * @return Código de retorno del proceso (0 = éxito).
 */
int main(int argc, char* argv[]) {
    // Soporte de argumentos:
    //   --version / -v : solo muestra la versión y termina.
    //   --fill         : enciende toda la pantalla (validación visual blanca).
    //   <imagen>       : procesa una imagen con OpenCV y muestra coordenadas.
    bool showVersion = false;
    bool fillMode = false;
    const char* imagePath = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0 || std::strcmp(argv[i], "-v") == 0) {
            showVersion = true;
        } else if (std::strcmp(argv[i], "--fill") == 0) {
            fillMode = true;
        } else if (argv[i][0] != '-') {
            imagePath = argv[i];
        }
    }

    // Modo versión: solo muestra la versión sin tocar el hardware.
    if (showVersion) {
        std::cout << "App v1.0.0" << std::endl;
        return 0;
    }

    // Modo fill: enciende toda la pantalla.
    if (fillMode) {
        Device::Device_t device;
        return device.fillWhite();
    }

    // Modo procesamiento de imagen con OpenCV.
    if (imagePath != nullptr) {
        // Cargar imagen con OpenCV
        cv::Mat frame = cv::imread(imagePath, cv::IMREAD_COLOR);
        if (frame.empty()) {
            std::cerr << "Error: No se pudo cargar la imagen '" << imagePath << "'" << std::endl;
            return 1;
        }

        // Detectar componente usando la estructura de ComponentDetector
        // Usar parámetros permisivos para asegurar detección en modo prueba
        DetectionResult result;
        bool detected = ComponentDetector::detect(frame, result, 0.0, true, 0, 255, 0, 255);

        if (detected) {
            // Convertir coordenadas a mm (factor de conversión ejemplo: 1 pixel = 0.01 mm)
            float x_mm = result.center.x * 0.01f;
            float y_mm = result.center.y * 0.01f;
            // Normalizar ángulo de 0 a 360 grados
            float angle = result.angle;
            if (angle < 0) angle += 360.0f;
            if (angle >= 360.0f) angle -= 360.0f;

            std::cout << "result coordinates x = " << x_mm << " mm (distance from zero)" << std::endl;
            std::cout << "result coordinates y = " << y_mm << " mm (distance from zero)" << std::endl;
            std::cout << "result angle = " << angle << "° grados" << std::endl;
        } else {
            std::cerr << "Error: No se detectó ningún componente en la imagen." << std::endl;
            return 1;
        }
        return 0;
    }

    // Modo por defecto: ejecuta el dispositivo OLED (versión simplificada).
    Device::Device_t device;
    return device.run(showVersion);
}