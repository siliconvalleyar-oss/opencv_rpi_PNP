/**
 * @file VisionProcessor.hpp
 * @brief Procesador de visión para sistema pick-and-place.
 *
 * @details Gestiona la captura de imágenes desde la cámara de Raspberry Pi
 * usando OpenCV y proporciona la interfaz para detectar componentes y
 * calcular su ángulo de orientación.
 */

#ifndef VISION_PROCESSOR_HPP
#define VISION_PROCESSOR_HPP

#include <opencv2/opencv.hpp>
#include "engine/ComponentDetector.hpp"
#include <string>

/**
 * @namespace VisionProcessor
 * @brief Espacio de nombres para el procesador de visión.
 */
namespace VisionProcessor {

/**
 * @class VisionProcessor
 * @brief Clase que encapsula la captura y procesamiento de imágenes.
 */
class VisionProcessor {
public:
    /**
     * @brief Constructor de VisionProcessor.
     * @param cameraDevice Dispositivo de cámara (p.ej. "/dev/video0").
     * @param width Ancho de la imagen capturada.
     * @param height Alto de la imagen capturada.
     */
    VisionProcessor(const std::string& cameraDevice = "/dev/video0",
                    int width = 640, int height = 480);

    /**
     * @brief Destructor de VisionProcessor.
     * Libera el recurso de la cámara.
     */
    ~VisionProcessor();

    /**
     * @brief Inicializa la cámara de captura.
     * @return true Si la cámara se abrió correctamente, false en caso contrario.
     */
    bool initCamera();

    /**
     * @brief Captura un nuevo fotograma y lo procesa.
     * @param result Estructura que recibirá los resultados de la detección.
     * @return true Si se capturó y procesó un frame, false en caso de error.
     */
    bool captureAndDetect(DetectionResult& result);

    /**
     * @brief Obtiene el puntero a la cámara VideoCapture.
     * @return Puntero al objeto VideoCapture (puede ser nulo si no hay cámara).
     */
    cv::VideoCapture* getCapture();

    /**
     * @brief Verifica si la cámara está abierta y lista.
     * @return true Si la cámara está abierta, false en caso contrario.
     */
    bool isCameraOpen() const;

private:
    /** @brief Objeto de captura de video de OpenCV. */
    cv::VideoCapture cap_;

    /** @brief Ancho de la imagen. */
    int width_;

    /** @brief Alto de la imagen. */
    int height_;

    /** @brief Indica si la cámara fue inicializada. */
    bool cameraInit_;

    /**
     * @brief Aplica preprocesamiento a un frame.
     * @param frame Frame de entrada en formato BGR.
     * @param gray Output en escala de grises (si useGrayscale=true).
     * @param threshold Output umbralizado.
     * @param useGrayscale Si true, convertir a gris; si false, usar espacio HSV.
     * @param useHSV Si true y useGrayscale=false, usar espacio HSV con umbral.
     * @param hueLow Lower bound for Hue.
     * @param hueHigh Upper bound for Hue.
     * @param satLow Lower bound for Saturation.
     * @param satUpper Upper bound for Saturation.
     */
    void preprocess(const cv::Mat& frame, cv::Mat& gray, cv::Mat& threshold,
                    bool useGrayscale = true, bool useHSV = true,
                    int hueLow = 10, int hueHigh = 100,
                    int satLow = 50, int satUpper = 255);
};

} // namespace VisionProcessor

#endif // VISION_PROCESSOR_HPP