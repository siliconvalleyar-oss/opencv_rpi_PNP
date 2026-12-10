/**
 * @file ComponentDetector.hpp
 * @brief Detector de componentes para sistema pick-and-place.
 *
 * @details Utiliza OpenCV para detectar componentes en imágenes capturadas
 * desde la cámara de Raspberry Pi. El pipeline incluye preprocesamiento,
 * detección de contornos y cálculo del ángulo de orientación using el borde
 * más largo del rectángulo mínimo para evitar ambigüedades.
 */

#ifndef COMPONENT_DETECTOR_HPP
#define COMPONENT_DETECTOR_HPP

#include <opencv2/opencv.hpp>
#include <string>

/**
 * @struct DetectionResult
 * @brief Resultado de la detección de un componente.
 */
struct DetectionResult {
    bool found;          ///< Si se encontró un componente
    cv::Point2f center;  ///< Centro del componente detectado
    float angle;         ///< Ángulo de orientación en grados
    cv::RotatedRect rect;///< Rectángulo rotado mínimo
};

/**
 * @namespace ComponentDetector
 * @brief Espacio de nombres para el detector de componentes.
 */
namespace ComponentDetector {

/**
 * @brief Detecta un componente en un frame de imagen.
 *
 * @param frame Frame de imagen en formato BGR (3 canales).
 * @param result Estructura que recibirá los resultados de la detección.
 * @param minArea Área mínima de contorno para considerar una detección (por defecto 1000).
 * @param useHSV Si true, convertir a espacio HSV antes de umbralizar (por defecto true).
 * @param hueLow Lower bound for Hue threshold (solo si useHSV=true).
 * @param hueHigh Upper bound for Hue threshold (solo si useHSV=true).
 * @param satLow Lower bound for Saturation threshold.
 * @param satUpper Upper bound for Saturation threshold.
 * @return true Si se detectó un componente, false en caso contrario.
 */
bool detect(const cv::Mat& frame, DetectionResult& result,
            double minArea = 1000.0,
            bool useHSV = true,
            int hueLow = 10, int hueHigh = 100,
            int satLow = 50, int satUpper = 255);

/**
 * @brief Calcula el ángulo a partir de un rectángulo rotado,
 * seleccionando siempre el borde más largo para evitar ambigüedades.
 *
 * @param rect Rectángulo rotado de minAreaRect.
 * @return Ángulo en grados respecto al eje horizontal (X), considerando el borde largo.
 */
float calculateAngleFromRect(const cv::RotatedRect& rect);

} // namespace ComponentDetector

#endif // COMPONENT_DETECTOR_HPP