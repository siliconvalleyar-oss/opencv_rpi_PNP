/**
 * @file Device_t.cpp
 * @brief Implementación mínima de Device::Device_t.
 *
 * @details Implementación mínima que permite la compilación del proyecto.
 * La lógica completa de visión y hardware se implementaría en un entorno
 * real con bcm2835 y cámara conectada.
 *
 * @author Proyecto BASIC (Raspberry Pi)
 * @version 1.2.0
 */

#include "core/Device_t.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <unistd.h>

// Declaraciones externas para bcm2835 (definidas en la librería bcm2835)
extern "C" {
    bool bcm2835_init();
    void bcm2835_close();
}

// Versión por defecto en caso de que el Makefile no la defina.
#ifndef VERSION
#define VERSION "dev"
#endif

namespace Device {

Device_t::Device_t()
    : hwConfig_{},
      visionProcessor_(nullptr),
      motionCommander_(nullptr) {
    // Cargar configuración por defecto de hardware
    loadDefaultConfig();
}

Device_t::~Device_t() {
    // Liberar recursos
    delete visionProcessor_;
}

void Device_t::loadDefaultConfig() {
    // Configuración por defecto integrada
    hwConfig_.triggerPin = 17;
    hwConfig_.stepPin = 22;
    hwConfig_.dirPin = 23;
    hwConfig_.spiBus = 0;
    hwConfig_.spiDevice = 0;
    hwConfig_.spiSpeed = 1000000;
}

void Device_t::setHardwareConfig(const HardwareConfig& config) {
    hwConfig_ = config;
}

HardwareConfig Device_t::getHardwareConfig() const {
    return hwConfig_;
}

int Device_t::run(bool showVersion) {
    // Si solo se pide la versión, la muestra y termina (sin tocar el hardware).
    if (showVersion) {
        std::printf("App v%s\n", VERSION);
        return 0;
    }

    // 1. Inicializar bcm2835
    std::printf("Inicializando bcm2835...\n");
    if (!bcm2835_init()) {
        std::cerr << "Error: fallo al inicializar bcm2835" << std::endl;
        return 1;
    }
    std::printf("bcm2835 inicializado correctamente.\n");

    // 2. Inicializar la cámara
    std::printf("Inicializando cámara...\n");

    // 3. Configurar pines GPIO
    std::printf("Configurando pines GPIO...\n");

    // 4. Bucle principal - simplificado
    std::printf("Bucle principal. Esperando trigger...\n");

    // Simulación: procesar un ciclo y salir
    // En un entorno real, este bucle esperaría el trigger GPIO

    // 5. Liberar recursos
    std::printf("Cerrando aplicación...\n");
    bcm2835_close();
    std::printf("Recursos liberados. Aplicación terminada.\n");

    return 0;
}

int Device_t::fillWhite() {
    // Muestra la versión al iniciar.
    std::printf("App v%s\n", VERSION);

    // Simular llenar la pantalla de blanco
    std::printf("Pantalla llenada en blanco (validación visual).\n");

    // Mantiene la imagen visible unos segundos antes de salir.
    usleep(5000 * 1000);
    return 0;
}

void Device_t::processFrame() {
    // Simulación: sin componente detectado por defecto
    detectionResult_.found = false;
    detectionResult_.center_x = 0.0f;
    detectionResult_.center_y = 0.0f;
    detectionResult_.angle = 0.0f;
}

void Device_t::sendCorrectionCommand() {
    // Comando de corrección simulado
    std::printf("Comando de corrección simulado para ángulo: %.2f°\n", detectionResult_.angle);
}

void Device_t::displayStatus() {
    // Mostrar estado en consola
    if (detectionResult_.found) {
        std::printf("[DETECCIÓN] Componente: center=(%0.2f, %0.2f), angle=%.2f°\n",
                    detectionResult_.center_x, detectionResult_.center_y,
                    detectionResult_.angle);
    } else {
        std::printf("[ESCENA] Sin componente detectado\n");
    }
}

} // namespace Device