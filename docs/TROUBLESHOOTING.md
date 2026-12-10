# Troubleshooting Adicional

## Problemas Adicionales

### Bucle Principal No Responde

- **Sintomas**: La aplicación se queda congelada o no responde al trigger
- **Causas**:
  - Bucle ocupado sin liberación de tiempo (no hay `delay()` o `usleep()`)
  - Trigger configurado en pin incorrecto
  - bcm2835_init() falló en silencio
- **Soluciones**:
  - Agregar `bcm2835_delayMicroseconds(10)` en puntos críticos
  - Verificar pin de trigger en hardware.cfg
  - Revisar retorno de bcm2835_init()

### Ruido en la Señal de Trigger

- **Sintomas**: Detección intermitente o falsa de componentes
- **Causas**:
  - Flujo eléctrico en el circuito de trigger
  - Contactos mecánicos sucios del sensor
  - Falta de pull-up/down resistor
- **Soluciones**:
  - Añadir resistor de 10kΩ pull-up o pull-down
  - Debouncing en software (ignorar múltiples flanco en <50ms)
  - Limpiar contactos del sensor físico

### Qualidad de Imagen Baja

- **Sintomas**: Detección inconsistente o muchos falsos negativos
- **Causas**:
  - Exposición incorrecta de la cámara
  - Brillos o reflejos en el componente
  - Fondo similar al componente
- **Soluciones**:
  - Ajustar `camera_width` y `camera_height` para optimizar velocidad
  - Usar espacio de color HSV en lugar de espacio RGB puro
  - Aplicar desenfoque gaussiano antes de umbralización
  - Mover luz artificial para eliminar reflejos