/**
 * @file ComponentDetector.cpp
 * @brief Implementación del detector de componentes usando OpenCV.
 *
 * @details Implementa el pipeline de visión industrial:
 * 1. Captura del fotograma en gris o color.
 * 2. Preprocesado: desenfoque, umbralización adaptativa o espacio HSV.
 * 3. Detección de contornos con cv::findContours.
 * 4. Para el contorno de mayor área, cálculo del rectángulo rotado mínimo.
 * 5. Cálculo del ángulo usando el borde más largo para evitar ambigüedades.
 */

#include "engine/ComponentDetector.hpp"
#include "opencv2/imgproc.hpp"
#include <cmath>

namespace ComponentDetector {

bool detect(const cv::Mat& frame, DetectionResult& result,
            double minArea, bool useHSV,
            int hueLow, int hueHigh,
            int satLow, int satUpper) {
    // 1. Convertir a espacio de color adecuado
    cv::Mat gray, hsv;
    if (useHSV) {
        cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);
    } else {
        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    }

    // 2. Preprocesamiento: umbralización
    cv::Mat thresholded;
    if (useHSV) {
        // Umbralización en espacio HSV - filtrar por rango de tono
        cv::Mat mask;
        cv::inRange(hsv,
                    cv::Scalar(hueLow, satLow, satLow),
                    cv::Scalar(hueHigh, satUpper, satUpper),
                    mask);
        // Aplicar morfología para eliminar ruido
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
        cv::morphologyEx(mask, thresholded, cv::MORPH_OPEN, kernel);
    } else {
        // Umbralización adaptativa sobre escala de grises
        cv::adaptiveThreshold(gray, thresholded, 255,
                              cv::ADAPTIVE_THRESH_GAUSSIAN_C,
                              cv::THRESH_BINARY, 11, 2);
    }

    // 3. Detección de contornos
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(thresholded, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // 4. Encontrar el contorno de mayor área que cumpla el mínimo
    double maxArea = 0;
    std::vector<cv::Point>* bestContour = nullptr;

    for (auto& contour : contours) {
        double area = cv::contourArea(contour);
        if (area > minArea && area > maxArea) {
            maxArea = area;
            bestContour = &contour;
        }
    }

    // 5. Si encontramos un componente suficiente, calcular rectángulo y ángulo
    if (bestContour != nullptr) {
        // Calcular rectángulo rotado mínimo
        cv::RotatedRect minRect = cv::minAreaRect(*bestContour);

        // Calcular ángulo usando el borde más largo
        float angle = calculateAngleFromRect(minRect);

        // Guardar resultados
        result.found = true;
        result.center = minRect.center;
        result.angle = angle;
        result.rect = minRect;
        return true;
    }

    // No se encontró componente
    result.found = false;
    result.center = cv::Point2f(0, 0);
    result.angle = 0.0f;
    return false;
}

float calculateAngleFromRect(const cv::RotatedRect& rect) {
    // Obtener los 4 puntos del rectángulo
    cv::Point2f points[4];
    rect.points(points);

    // Calcular longitudes de los dos bordes adyacentes
    // Punto 0-1 y punto 1-2 son bordes adyacentes
    cv::Point2f p0 = points[0];
    cv::Point2f p1 = points[1];
    cv::Point2f p2 = points[2];

    // Vector borde 0-1 y vector borde 1-2
    float dx1 = p1.x - p0.x;
    float dy1 = p1.y - p0.y;
    float dx2 = p2.x - p1.x;
    float dy2 = p2.y - p1.y;

    // Longitudes al cuadrado
    float len1_sq = dx1 * dx1 + dy1 * dy1;
    float len2_sq = dx2 * dx2 + dy2 * dy2;

    // Determinar cuál es el borde más largo
    // Si len1 > len2, el borde 0-1 es el largo; sino, el borde 1-2 es el largo
    float angle;

    if (len1_sq >= len2_sq) {
        // Usar el borde 0-1 como referencia
        // El ángulo de minAreaRect es relativo al lado corto a veces,
        // pero aquí usamos el producto punto para ser consistente
        // Ángulo del borde 0-1 respecto al eje X
        angle = std::atan2(dy1, dx1) * 180.0f / CV_PI;

        // Normalizar a [0, 180) rangos
        if (angle < 0) angle += 180.0f;
        if (angle >= 180.0f) angle -= 180.0f;
    } else {
        // Usar el borde 1-2 como referencia
        angle = std::atan2(dy2, dx2) * 180.0f / CV_PI;

        // Normalizar a [0, 180) rangos
        if (angle < 0) angle += 180.0f;
        if (angle >= 180.0f) angle -= 180.0f;
    }

    return angle;
}

} // namespace ComponentDetector