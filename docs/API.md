# API Documentation

## Namespace Device

### Class Device::Device_t

#### Métodos públicos

- `run()` - Bucle principal de la aplicación
  - Inicializa bcm2835, cámara y pines GPIO
  - Bucle: consulta trigger, captura frame, detecta componente, envía comandos
  - Limpia recursos al salir

#### Estructura de Detección (retornada por ComponentDetector)

- `found` (bool) - Indica si se detectó un componente
- `center` (cv::Point2f) - Centro del componente detectado
- `angle` (float) - Ángulo de orientación en grados

### Funciones de Utilidad

- `mostrarVersion()` - Imprime la versión por consola (App v1.2.3)
- `procesarTrigger()` - Verifica el estado del pin GPIO trigger
- `enviarComando(angle)` - Envía comando de corrección a la máquina

## Headers Principales

- `include/core/Device_t.hpp` - Definición de Device_t
- `include/engine/VisionProcessor.hpp` - Procesamiento de visión
- `include/engine/ComponentDetector.hpp` - Detección de componentes
- `include/engine/MotionCommander.hpp` - Comandos de movimiento
- `include/oled/SSD1306_OLED.hpp` - Control de pantalla OLED
- `include/nlohmann/json.hpp` - Librería JSON