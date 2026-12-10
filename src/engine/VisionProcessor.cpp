/**
 * @file VisionProcessor.cpp
 * @brief Implementación del procesador de visión para Raspberry Pi.
 *
 * @details Implementa la captura de imágenes desde la cámara y el pipeline
 * de procesamiento: conversión de color, preprocesamiento, detección de
 * contornos y detección de componentes.
 */

#include "engine/VisionProcessor.hpp"
#include <opencv2/highgui/highgui.hpp>
#include <iostream>

namespace VisionProcessor {

VisionProcessor::VisionProcessor(const std::string& /*cameraDevice*/,
                                 int width, int height)
    : width_(width), height_(height), cameraInit_(false), cap_() {
    // Constructor: configurar dimensiones y crear objeto de captura vacío
    // Parámetro cameraDevice ignorado intencionadamente para simplificación;
    // la cámara se abre en initCamera() usando /dev/video0 por defecto.
}

VisionProcessor::~VisionProcessor() {
    // Liberar cámara en destructor si está abierta
    if (cap_.isOpened()) {
        cap_.release();
    }
}

bool VisionProcessor::initCamera() {
    // Intentar abrir la cámara especificada por el dispositivo
    // Fallback a /dev/video0 por defecto
    if (!cap_.isOpened()) {
        cap_.open("/dev/video0");
    }

    if (!cap_.isOpened()) {
        // Fallback a dispositivo por defecto (0)
        cap_.open(0);
    }

    if (cap_.isOpened()) {
        // Establecer dimensiones si la cámara lo permite
        cap_.set(cv::CAP_PROP_FRAME_WIDTH, width_);
        cap_.set(cv::CAP_PROP_FRAME_HEIGHT, height_);
        cameraInit_ = true;
        return true;
    }
    return false;
}

bool VisionProcessor::captureAndDetect(DetectionResult& result) {
    if (!cap_.isOpened()) {
        if (!initCamera()) {
            std::cerr << "Error: No se pudo abrir la cámara" << std::endl;
            return false;
        }
    }

    // Capturar nuevo fotograma
    cv::Mat frame;
    cap_ >> frame;

    if (frame.empty()) {
        std::cerr << "Error: Frame vacío capturado" << std::endl;
        return false;
    }

    // Aplicar pipeline de detección usando ComponentDetector
    // Usar espacio HSV por defecte para detección de componentes de color
    bool found = ComponentDetector::detect(frame, result,
                                           1000.0,  // minArea
                                           true,     // useHSV
                                           10, 100, // hueLow, hueHigh
                                           50, 255); // satLow, satUpper

    (void)found; // Evitar warning de variable no usada
    return true;
}

cv::VideoCapture* VisionProcessor::getCapture() {
    return &cap_;
}

bool VisionProcessor::isCameraOpen() const {
    return cap_.isOpened();
}

} // namespace VisionProcessor