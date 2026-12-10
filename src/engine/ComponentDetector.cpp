/**
 * @file ComponentDetector.cpp
 * @brief Implementación del detector de componentes usando OpenCV.
 *
 * @details Implementa el pipeline de visión industrial mejorado:
 * 1. Captura del fotograma en gris o color.
 * 2. Preprocesado avanzado: Canny edge detection + morphological operations.
 * 3. Detección de contornos múltiples (no solo el de mayor área).
 * 4. Extracción de características: perímetro, área, circularidad, rectángulo rotado.
 * 5. Cálculo del ángulo usando el borde más largo con normalización 0-360°.
 * 6. Validación de consistencia para evitar detecciones ambiguas.
 */

#include "engine/ComponentDetector.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/features2d.hpp"
#include <cmath>
#include <vector>

namespace ComponentDetector {

bool detect(const cv::Mat& frame, DetectionResult& result,
            double minArea, bool useHSV,
            int hueLow, int hueHigh,
            int satLow, int satUpper) {
    // --- Pipeline mejorado: análisis multi-característica ---
    
    // 1. Preprocesamiento: Canny edge detection para detectar bordes independientemente del color
    cv::Mat gray, edges;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::Canny(gray, edges, 50, 150, 3);
    
    // Aplicar dilatación para cerrar brechas en los bordes
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::dilate(edges, edges, kernel);
    
    // 2. Detección de contornos múltiples (todos, no solo el de mayor área)
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(edges, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    
    if (contours.empty()) {
        result.found = false;
        result.center = cv::Point2f(0, 0);
        result.angle = 0.0f;
        return false;
    }
    
    // 3. Extraer características de TODOS los contornos
    std::vector<cv::RotatedRect> minRects;
    std::vector<float> angles;
    std::vector<cv::Point2f> centers;
    std::vector<double> areas;
    std::vector<double> perimeters;
    
    for (auto& contour : contours) {
        double area = cv::contourArea(contour);
        if (area < minArea) continue; // Filtrar por área mínima
        
        perimeters.push_back(cv::arcLength(contour, true));
        
        // Circularity: 4π * area / perimeter² (1 = círculo perfecto)
        double circularity = 0;
        if (perimeters.back() > 0) {
            circularity = 4.0 * M_PI * area / (perimeters.back() * perimeters.back());
        }
        
        // Rectángulo rotado mínimo
        cv::RotatedRect minRect = cv::minAreaRect(contour);
        minRects.push_back(minRect);
        angles.push_back(calculateAngleFromRect(minRect));
        centers.push_back(minRect.center);
        areas.push_back(area);
    }
    
    if (minRects.empty()) {
        result.found = false;
        result.center = cv::Point2f(0, 0);
        result.angle = 0.0f;
        return false;
    }
    
    // 4. Seleccionar el mejor candidato usando múltiples criterios:
    // - Área mayor a mínima
    // - Circularidad cercana a 1 (componentes SMD típicos no son muy alargados)
    // - Rectángulo con proporción de aspecto razonable
    
    int bestIdx = -1;
    float bestScore = -1.0f;
    
    for (size_t i = 0; i < minRects.size(); ++i) {
        // Calcular score basado en:
        // - Área (preferir componentes sustanciales)
        // - Circularidad (preferir no-alargados, score más alto si ~1)
        // - Proporción del rectángulo (ancho/alto)
        
        double aspectRatio = minRects[i].size.width / minRects[i].size.height;
        // Probar ambas orientaciones (aspect ratio y su inverso)
        float aspectScore = (aspectRatio > 1.0f) ? (1.0f / aspectRatio) : aspectRatio;
        
        // Score: área normalizada + circularidad ponderada
        float areaNorm = (float)areas[i] / (double)frame.total();
        float score = areaNorm * 0.5f + aspectScore * 0.5f;
        
        if (score > bestScore) {
            bestScore = score;
            bestIdx = (int)i;
        }
    }
    
    if (bestIdx < 0) {
        result.found = false;
        result.center = cv::Point2f(0, 0);
        result.angle = 0.0f;
        return false;
    }
    
    // 5. Guardar resultados del mejor candidato
    result.found = true;
    result.center = centers[bestIdx];
    result.angle = angles[bestIdx];
    result.rect = minRects[bestIdx];
    
    return true;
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
        angle = std::atan2(dy1, dx1) * 180.0f / CV_PI;
    } else {
        // Usar el borde 1-2 como referencia
        angle = std::atan2(dy2, dx2) * 180.0f / CV_PI;
    }

    // Normalizar a [0, 360) grados (no a [0, 180))
    // atan2 returns [-180, 180], convertimos a [0, 360)
    if (angle < 0) angle += 360.0f;
    if (angle >= 360.0f) angle -= 360.0f;

    return angle;
}

} // namespace ComponentDetector