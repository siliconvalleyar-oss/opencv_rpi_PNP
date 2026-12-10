/**
 * @file MotionCommander.cpp
 * @brief Implementación del comandante de movimiento para Raspberry Pi.
 *
 * @details Envía comandos de corrección a la maquinaria usando bcm2835
 * para GPIO (pulsos paso/dirección) o SPI. El comando es relativo al ángulo
 * detectado: se calcula cuánto debe girar la boquilla para alinear el componente.
 */

#include "engine/MotionCommander.hpp"
#include <bcm2835.h>
#include <cstdio>
#include <cstdlib>

namespace MotionCommander {

MotionCommander::MotionCommander()
    : stepPin_(0), dirPin_(0), spiBus_(0), spiDevice_(0), spiSpeed_(1000000) {
    // Constructor: configurar valores por defecto
}

MotionCommander::~MotionCommander() {
    // Cerrar bcm2835 si está inicializado
    if (bcm2835_init()) {
        bcm2835_close();
    }
}

bool MotionCommander::init() {
    // Inicializar bcm2835
    if (!bcm2835_init()) {
        std::cerr << "Error: No se pudo inicializar bcm2835" << std::endl;
        return false;
    }

    // Por defecto, configurar pines (serán sobrescritos con setPins())
    // No hacer nada aquí, setPins() lo configurará explícitamente

    return true;
}

bool MotionCommander::sendCommand(float angle, const std::string& action,
                                  CommandResult& result) {
    // Enviar comando relativo al ángulo detectado
    // La lógica de conversión debe estar comentada y ser ajustable mediante
    #if 0
    // Ejemplo de lógica de conversión (comentar/descomentar según necesidad):
    // - El ángulo detectado es el ángulo actual del componente respecto horizontal
    // - El sistema necesita girar la boquilla para alinear el componente
    // - Comando relativo: enviar el ángulo detectado (o su signo) para corregir
    #endif

    result.success = false;
    result.angleSent = angle;
    result.action = action;

    if (action == "girar") {
        // Comando relativo: girar según el ángulo detectado
        // Si angle es -12.5, enviar comando de -12.5 grados (o el equivalente en pulsos)
        return sendStepCommand(angle, 0.088f, result);
    } else if (action == "colocar") {
        // Comando de colocar - enviar strobe para indicar que el componente está alineado
        return sendStrobe(dirPin_, 50);
    } else if (action == "strobe") {
        // Simple strobe
        return sendStrobe(stepPin_, 50);
    }

    // Por defecto, intentar enviar como paso/dirección
    return sendStepCommand(angle, 0.088f, result);
}

bool MotionCommander::sendStepCommand(float angle, float stepsPerDegree,
                                      CommandResult& result) {
    // Calcular número de pulsos basándonos en los pasos por grado
    // stepsPerDegree viene de config.cfg (default: 0.088 = ~11.36 grados por pulso)
    // Número de pulsos = angle / stepsPerDegree
    // Pero stepsPerDegree es "grados por pulso", así que:
    // pulsos = angle / stepsPerDegree

    if (stepsPerDegree <= 0) {
        stepsPerDegree = 0.088f;  // Valor por defecto: ~11.36 pulso/grado
    }

    // Calcular pulsos necesarios
    int pulses = static_cast<int>(std::abs(angle) / stepsPerDegree);

    // Asegurar al menos un pulso si hay algún ángulo
    if (std::abs(angle) > 0 && pulses == 0) {
        pulses = 1;
    }

    // Determinar dirección según el signo del ángulo
    // Si angle es positivo, un sentido; si negativo, el otro
    if (dirPin_ >= 0) {
        bcm2835_gpio_write(dirPin_, angle >= 0 ? HIGH : LOW);
    }

    // Generar pulsos de paso
    for (int i = 0; i < pulses; i++) {
        bcm2835_gpio_write(stepPin_, HIGH);
        bcm2835_delay(1);  // Pulso corto
        bcm2835_gpio_write(stepPin_, LOW);
        bcm2835_delay(1);  // Espacio entre pulsos
    }

    // Enviar pulso de strobe para indicar que el comando está listo
    if (dirPin_ >= 0) {
        sendStrobe(dirPin_, 50);
    }

    result.success = true;
    result.angleSent = angle;
    return true;
}

bool MotionCommander::sendStrobe(int pin, int duration_ms) {
    // Generar un pulso de enable/strobe
    if (bcm2835_init()) {
        bcm2835_gpio_write(pin, HIGH);
        bcm2835_delay(duration_ms);
        bcm2835_gpio_write(pin, LOW);
    }
    return true;
}

void MotionCommander::setPins(int stepPin, int dirPin) {
    stepPin_ = stepPin;
    dirPin_ = dirPin;

    // Configurar pines como salida
    if (bcm2835_init()) {
        bcm2835_gpio_fsel(stepPin_, BCM2835_GPIO_FSEL_OUTP);
        bcm2835_gpio_fsel(dirPin_, BCM2835_GPIO_FSEL_OUTP);

        // Estado inicial: bajo
        bcm2835_gpio_write(stepPin_, LOW);
        bcm2835_gpio_write(dirPin_, LOW);
    }
}

void MotionCommander::setSPI(int bus, int device, int speed) {
    spiBus_ = bus;
    spiDevice_ = device;
    spiSpeed_ = speed;

    // Inicializar bus SPI
    if (bcm2835_init()) {
        bcm2835_spi_begin();
        bcm2835_spi_setBitOrder(BCM2835_SPI_BIT_ORDER_MSBFIRST);
        // Usar divisor en lugar de clock_divide_from_rate que no está disponible
        // divisor = bcm2835_get_clock / speed
        // Aproximado: divider = 1000000 / speed (para clock de 1MHz)
        int divider = 1;
        bcm2835_spi_setClockDivider(divider);
    }
}
} // namespace MotionCommander