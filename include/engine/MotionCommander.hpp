/**
 * @file MotionCommander.hpp
 * @brief Comando de movimiento para sistema pick-and-place.
 *
 * @details Envía comandos de corrección a la maquinaria usando bcm2835
 * para GPIO (pulsos paso/dirección) o SPI. El comando es relativo al ángulo
 * detectado: se calcula cuánto debe girar la boquilla para alinear el componente.
 */

#ifndef MOTION_COMMANDER_HPP
#define MOTION_COMMANDER_HPP

#include <bcm2835.h>
#include <string>
#include "engine/ComponentDetector.hpp"

/**
 * @namespace MotionCommander
 * @brief Espacio de nombres para el comandante de movimiento.
 */
namespace MotionCommander {

/**
 * @struct CommandResult
 * @brief Resultado del comando enviado a la maquinaria.
 */
struct CommandResult {
    bool success;        ///< Si el comando se envió correctamente
    std::string action;  ///< Acción realizada (girar, colocar, etc.)
    float angleSent;     ///< Ángulo enviado en grados
};

/**
 * @class MotionCommander
 * @brief Clase que envía comandos de corrección a la maquinaria.
 */
class MotionCommander {
public:
    /**
     * @brief Constructor de MotionCommander.
     * Inicializa la configuración desde los archivos de configuración.
     */
    MotionCommander();

    /**
     * @brief Destructor de MotionCommander.
     * Cierra la conexión bcm2835.
     */
    ~MotionCommander();

    /**
     * @brief Inicializar bcm2835 y configurar pines.
     * @return true Si la inicialización fue exitosa, false en caso contrario.
     */
    bool init();

    /**
     * @brief Enviar un comando de corrección basado en el ángulo detectado.
     *
     * El ángulo detectado se usa para calcular cuánto debe girar la boquilla
     * para alinear el componente. El comando es relativo:
     * - Si el ángulo es negativo, girar en sentido antihorario
     * - Si el ángulo es positivo, girar en sentido horario
     *
     * @param angle Ángulo detectado en grados (puede ser negativo).
     * @param action Acción a realizar: "girar", "colocar", "strobe".
     * @param result Estructura que recibirá el resultado del comando.
     * @return true Si el comando se envió correctamente.
     */
    bool sendCommand(float angle, const std::string& action,
                     CommandResult& result);

    /**
     * @brief Generar pulsos GPIO de paso y dirección para girar la boquilla.
     *
     * @param angle Grados a girar (puede ser negativo para dirección inversa).
     * @param stepsPerDegree Pasos por grado (configurable, default de config.cfg).
     * @param result Estructura que recibirá el resultado del comando.
     * @return true Si los pulsos se generaron correctamente.
     */
    bool sendStepCommand(float angle, float stepsPerDegree,
                         CommandResult& result);

    /**
     * @brief Enviar un pulso de strobe (señal lista) en un pin GPIO.
     * @param pin Pin GPIO donde enviar el strobe.
     * @param duration_ms Duración en milisegundos del pulso.
     * @return true Si el strobe se envió correctamente.
     */
    bool sendStrobe(int pin, int duration_ms = 50);

    /**
     * @brief Configurar los pines GPIO para paso y dirección.
     * @param stepPin Pin GPIO para pulsos de paso.
     * @param dirPin Pin GPIO para dirección de giro.
     */
    void setPins(int stepPin, int dirPin);

    /**
     * @brief Configurar el bus SPI para comunicación con controlador externo.
     * @param bus SPI bus number (0 o 1).
     * @param device SPI device number (0 o 1).
     * @param speed SPI speed en Hz.
     */
    void setSPI(int bus, int device, int speed);

private:
    /** @Pin GPIO para paso de motor */
    int stepPin_;

    /** @Pin GPIO para dirección de motor */
    int dirPin_;

    /** @Configuración SPI */
    int spiBus_;

    /** @Dispositivo SPI */
    int spiDevice_;

    /** @Velocidad SPI en Hz */
    int spiSpeed_;
};

} // namespace MotionCommander

#endif // MOTION_COMMANDER_HPP