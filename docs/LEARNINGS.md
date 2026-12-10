# Learning

## Aprendizajes del Proyecto

### Integración OpenCV + bcm2835

- OpenCV funciona bien con cámaras V4L2 en Raspberry Pi
- El bucle principal debe ser no-bloqueante para responder triggers
- La detección de ángulos requiere seleccionar el borde más largo para evitar ambigüedades

### Control GPIO/SPI

- Los pulsos paso/dirección son intuitivos pero requieren calibración
- La comunicación SPI es más rápida pero requiere configuración cuidadosa
- El trigger GPIO reduce significativamente el procesamiento innecesario

### Desafíos Encontrados

- `cv::minAreaRect` puede devolver ángulos ambiguos (referencia lado corto vs largo)
- La umbralización depende mucho de las condiciones de iluminación
- El timing de los pulsos GPIO debe ser consistente para movimientos suaves