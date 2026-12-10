# Análisis de Integración Pick-and-Place: OpenCV + Smoothieware

## Versión: 2.0.0
## Fecha: 2026-12-10
## Autor: Proyecto BASIC (Raspberry Pi)

---

## 1. Estado Actual de las Ramas

| Rama | Commits | Funcionalidad Principal |
|------|---------|------------------------|
| **OPENCV_CAM_RPI** | eb974f1 | Proyecto base PROMPT.md: visión + bcm2835 |
| **main** | 1ea873c | README y estructura inicial |
| **opencv-image-processing** | b8d98e2 | Detección con Canny + features multi-contour |
| **analysis-improvement** | b8d98e2 | Igual que opencv-image-processing |
| **opencv_analize_img** | eb974f1 | Proyecto original sin mejoras |
| **smoothie-integration** | 28a39db | **Integración Smoothieware + visión mejorada** |
| **vision-analysis-v2** | 28a39db | Igual que smoothie-integration |

---

## 2. Análisis Profundo: Pick-and-Place en Smoothieware

### 1.1 Documentación de Referencia

El proyecto Smoothieware en `/mnt/disk/src/raspberry_src/Smoothieware` contiene:

- **Documento clave**: `docs/pick-and-place.md` - Configuración completa para pick-and-place
- **Documento hardware**: `docs/raspberry-pi-setup.md` - Setup completo de Raspberry Pi 4
- **Ejes soportados**: X, Y, Z, A (rotary/turntable)
- **Pines BCM2835**: Mapeo detallado para 4 ejes
- **G-code set**: Macros pick (`M4`) y place (`M5`)

### 1.2 Configuración de Ejes

```ini
; Configuración de ejes para pick-and-place
alpha_steps_per_mm        100.0   # X axis
beta_steps_per_mm         100.0   # Y axis
gamma_steps_per_mm        400.0   # Z axis
delta_steps_per_mm        100.0   # A axis (rotation)

; Max rates
alpha_max_rate            1000.0
beta_max_rate             1000.0
gamma_max_rate            500.0
delta_max_rate            500.0

; Acceleration
alpha_acceleration        200.0
beta_acceleration         200.0
gamma_acceleration        200.0
delta_acceleration        200.0

; Pines de tool change
tool_change_pin           17
solenoid_pin              27    # Vacuum/suction control
```

### 1.3 Macros G-code para Pick-and-Place

#### Operación Pick (Agarre)
```
G91                    # Relative positioning
G0 Z5                  # Raise Z
G0 X0 Y0               # Move to pick position
G0 Z-5                 # Lower Z (pick)
M4                     # Activate vacuum/suction
G0 Z10                 # Raise Z
```

#### Operación Place (Colocación)
```
G91                    # Relative positioning
G0 Z10                 # Raise Z
G0 X10 Y10             # Move to place position
G0 Z-5                 # Lower Z (place)
M5                     # Deactivate vacuum
G0 Z10                 # Raise Z
```

### 1.4 Mapeo de Pines BCM2835

| Función | GPIO Recomendado | Comentario |
|---------|-----------------|------------|
| **Step X** | GPIO 23 | Debe coincidir con nuestro proyecto |
| **Dir X** | GPIO 24 | Igual que nuestro proyecto |
| **Step Y** | GPIO 4 (USR0) | Reasignación recomendada |
| **Dir Y** | GPIO 12 (PWM0) | Safe alternative |
| **Step Z** | GPIO 17 | Igual que nuestro proyecto |
| **Dir Z** | GPIO 25 | Igual que nuestro proyecto |
| **Solenoid/Vacuum** | GPIO 27 | Control M4/M5 |
| **Enable** | GPIO 26 | Igual que nuestro proyecto |

### 1.5 Conflictos de Pines Críticos

| Pin | Conflicto Potencial | Solución |
|-----|--------------------|----------|
| **GPIO 27** | Usado por Dir Y y opcional Laser/Must | Reasignar a GPIO 12 |
| **GPIO 22** | Usado por Step Y y potentially Coolant/Mist | Reasignar a GPIO 4 |
| **GPIO 21** | Usado por Spindle y potentially Coolant | Usar GPIO 21 exclusivo |

---

## 3. Arquitectura de Integración Propuesta

### 3.1 Flujo de Trabajo Completo

```mermaid
flowchart TD
    subgraph "Proyecto OpenCV (Raspberry Pi)"
        A[Vision Module] -->|1. Coordenadas (x,y,angle)| B[Decision Engine]
        B -->|2. G-code Command| C[SmoothieBridge]
        C -->|3. Status Feedback| B
        B -->|4. Log to SQLite| D[Database]
    end
    
    subgraph "Smoothieware Controller"
        E[4-Axis Motion Controller] -->|Step/Dir Signals| F[Stepper Drivers]
        E -->|M4/M5 Signals| G[Vacuum Pump]
        E -->|Position Feedback| C
    end
    
    subgraph "Logging & ML"
        D[SQLite Database] -->|Statistics| H[Dashboard]
        D -->|Component Library| B
    end
```

### 3.2 Comunicación Serial

**Protocolo**: UART a 115200 baudios

** Comandos enviados de nuestro proyecto a Smoothieware**:

```cpp
// Enviar comando pick
bool send_pick(float x, float y, float angle) {
    std::string gcode = "G91 G0 Z-5 M4";  // Lower Z, activate vacuum
    // Relative move to component position (relative to current)
    // send_gcode("G0 X" + std::to_string(x) + " Y" + std::to_string(y));
    return serial_write(gcode);
}

// Enviar comando place
bool send_place(float x, float y) {
    std::string gcode = "G91 G0 Z10 G0 X" + std::to_string(x) +
                       " G0 Y" + std::to_string(y) + " G0 Z-5 M5";
    return serial_write(gcode);
}

// Consultar posición actual
std::string get_position() {
    send_gcode("M114");  // Report position
    // Parse response: "X:... Y:... Z:..."
    return read_response();
}
```

### 3.2 Estructura de Datos Compartida

```cpp
// Datos que fluyen entre nuestros proyecto y Smoothieware
struct PickPlaceData {
    float x_mm;           // Coordenada X en mm
    float y_mm;           // Coordenada Y en mm
    float angle_deg;      // Ángulo 0-360°
    std::string component_type;  // "R", "C", "IC", etc.
    float confidence;     // Confianza ML (0.0-1.0)
    bool pickup_complete; // ¿Pick finished OK?
    bool place_complete;  // ¿Place finished OK?
    std::string smoothie_response;  // Respuesta G-code
};
```

### 3.3 Base de Datos SQLite Mejorada

```sql
CREATE TABLE IF NOT EXISTS detections (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    timestamp REAL NOT NULL DEFAULT (strftime('%s','now')),
    image_path TEXT,
    component_type TEXT,          -- "R", "C", "IC", "UNKNOWN"
    x_mm REAL,
    y_mm REAL,
    angle_deg REAL,             -- 0 a 360
    confidence REAL,            -- 0.0 a 1.0
    smoothie_command TEXT,      -- Último G-code enviado
    smoothie_response TEXT,     -- Respuesta de Smoothieware
    placement_success INTEGER   -- 1=éxito, 0=falla, NULL=pendiente
);

CREATE TABLE IF NOT EXISTS component_library (
    component_type TEXT UNIQUE,
    model_path TEXT,            -- Ruta modelo TFLite o features
    avg_x_mm REAL,              -- Posición promedio histórica
    avg_y_mm REAL,
    tolerance_mm REAL,          -- Tolerancia ± mm
    success_count INTEGER DEFAULT 0,
    failure_count INTEGER DEFAULT 0,
    first_seen REAL DEFAULT (strftime('%s','now'))
);
```

### 3.4 Flujo de Trabajo Completo Paso a Paso

```
ESTADO INICIAL: IDLE
    │
    └─→ Controlador envía: "NUEVA LECTURA"
        │
        ▼
ESTADO: CAPTURA
    │
    ├─→ Cámara captura frame (640x480 o similar)
    ├─→ ComponentDetector::detect() → (x, y, angle, tipo_ML)
    ├─→ VisionLogger::log_detection() → SQLite
    │   ├─ Guardar: timestamp, image_path, type, x, y, angle, confidence
    │   └─ Consultar component_library para validación
    │
    ▼
ESTADO: PROCESAMIENTO
    │
    ├─→ Validar posición vs component_library
    │   ├─ Si conocido y dentro de tolerance → ✓ Validar
    │   └─ Si nuevo o fuera de tolerance → ? Marcar como "nuevo tipo"
    │
    ▼
ESTADO: MOVER
    │
    ├─→ Enviar a Smoothieware: G91 G0 Z-5 M4 (pick)
    ├─→ Enviar: G0 X{x} Y{y} (mover a posición)
    ├─→ Enviar: G0 Z10 M5 (soltar)
    ├─→ Esperar respuesta Smoothieware "OK"
    │   └─ Si OK → placement_success = 1
    │   └─ Si error → placement_success = 0, loguear error
    │
    ▼
ESTADO: COMPLETADO
    │
    └─→ Retornar a IDLE con reporte completo
```

### 4. Implementación en Nuestro Proyecto

#### 4.1 Actualizaciones a `config/hardware.cfg`

```ini
; Mapeo cruzado: Nuestro proyecto vs Smoothieware
; Ejes paso/dirección
alpha_step_pin     23   ; GPIO 23 - Must match Smoothieware
alpha_dir_pin      24   ; GPIO 24 - Must match Smoothieware

; Eje Y - Reasignado para evitar conflictos
beta_step_pin      4    ; GPIO 4 (USR0) - Safe alternative
beta_dir_pin       12   ; GPIO 12 (PWM0) - Safe alternative

; Eje Z
gamma_step_pin     17   ; GPIO 17 - Must match
gamma_dir_pin      25   ; GPIO 25 - Must match

; Control de vacío/solenoide
solenoid_pin       27   ; GPIO 27 - M4/M5 control
; Could also map to our existing pinout

; Pines opcionales
enable_pin         26   ; GPIO 26 - Stepper enable
; endstop_x_pin     14   ; GPIO 14 - Opcional
; endstop_y_pin     15   ; GPIO 15 - Opcional
; endstop_z_pin     1    ; GPIO 1 - Opcional
```

#### 4.2 Nueva Clase: `SmoothieBridge`

Archivo propuesto: `src/engine/SmoothieBridge.hpp/.cpp`

```cpp
// Resumen: Puente de comunicación entre nuestro proyecto y Smoothieware
// Responsabilidades:
// - Enviar G-codes a Smoothieware via serial UART
// - Parsear respuestas recibidas
// - Mantener estado sincronizado
// - Logging de operaciones pick-and-place

class SmoothieBridge {
public:
    bool init(const std::string& port = "/dev/ttyAMA0", int baud = 115200);
    bool is_connected() const;
    
    // Operaciones pick-and-place
    bool pickup(float x_mm, float y_mm, float angle_deg);
    bool place(float x_mm, float y_mm);
    std::string get_current_position();
    
    // Logging integrado
    void log_operation(const PickPlaceData& data, bool success);
    
    // Estado
    bool has_homed() const;
    float get_x_position() const;
    float get_y_position() const;
    float get_z_position() const;
    
private:
    // Comunicación serial
    class SerialPort serial_;
    
    // Buffer de respuestas
    std::string last_response_;
    std::chrono::time_point last_response_time_;
    
    // Timeouts
    constexpr static int SERIAL_TIMEOUT_MS = 500;
    constexpr static int MOTOR_EXECUTION_MS = 200;
    
    // Helper methods
    bool send_gcode(const std::string& gcode);
    std::string wait_for_ack(int timeout_ms = 1000);
    std::string parse_position_response(const std::string& response);
};
```

#### 4.3 Integración en `main.cpp`

```cpp
// Al inicio del main
SmoothieBridge bridge;
if (!bridge.init()) {
    std::cerr << "Warning: Could not connect to Smoothieware" << std::endl;
    // Continuar sin control de hardware, modo solo visión
}

// Bucle principal mejorado
while (true) {
    switch (mode) {
        case IDLE:
            // Esperar comando
            if (has_new_command()) {
                mode = CAPTURE;
            }
            break;
            
        case CAPTURE:
            // 1. Capturar frame
            frame = capture_frame();
            
            // 2. Detectar componente
            DetectionResult det = detect_component(frame);
            
            // 3. Clasificar con ML
            std::string type = classify_ml(frame, det.rect);
            float confidence = get_ml_confidence();
            
            // 4. Loguear
            PickPlaceData data{
                .x_mm = det.center.x,
                .y_mm = det.center.y,
                .angle_deg = det.angle,
                .component_type = type,
                .confidence = confidence,
                .pickup_complete = false,
                .place_complete = false
            };
            bridge.log_operation(data, false);
            
            // 5. Enviar a Smoothieware
            bridge.pickup(data.x_mm, data.y_mm, data.angle_deg);
            
            // 6. Esperar confirmación
            if (bridge.wait_for_ack()) {
                data.pickup_complete = true;
                mode = PLACE;
            } else {
                // Retry o error handling
                mode = IDLE;
            }
            break;
            
        case PLACE:
            // Similar para operación place
            mode = IDLE;
            break;
    }
    
    std::this_thread::sleep_for(50ms);
    // Verificar comandos externos, etc.
}
```

### 5. Testing y Validación

#### 5.1 Test de Comunicación Serial

```bash
# 1. Verificar conexión
screen /dev/ttyAMA0 115200
# Debería mostrar cursor parpadeando

# 2. Enviar prueba
M115
# Debería responder con versión y capacidades

# 3. Test movimiento básico
G0 X10 Y10 F1000
# Debería mover los ejes X e Y (cuidado: ¡que nothing esté en el camino!)

# 4. Test pick-and-place
G91 G0 Z-5 M4   # Pick (bajar vacío)
G0 X50 Y50      # Mover a posición X50 Y50
G0 Z10 M5       # Place (soltar vacío)
```

#### 5. Test de Detección Visual

```bash
# Probar con imágenes de prueba
./bin/app /tmp/imagen_1.png
# Debería mostrar:
# result coordinates x = X.XX mm
# result coordinates y = X.XX mm
# result angle = X.XXX° grados

# Con las imágenes mejoradas
./bin/app pics/smd_00.png
# Debería mostrar coordenadas diferentes a smd_01.png
```

### 6. Roadmap de Implementación

#### Fase 1: Logging Básico (Semana 1)
- [x] Agregar VisionLogger a proyecto existente
- [x] Crear tabla SQLite `detections`
- [x] Loggear cada detección con timestamp, coordenadas, ángulo
- [ ] Verificar que los datos se guardan correctamente

#### Fase 2: Clasificación ML (Semanas 2-3)
- [ ] Entrenar modelo TFLite pequeño (32x32 o 64x64 pixeles)
- [ ] Convertir a TFLite format
- [ ] Agregar inference al bucle de visión
- [ ] Clases iniciales: resistor, capacitor, IC
- [ ] Integrar clasificación en DetectionResult

#### Fase 3: Sincronización Smoothieware (Semanas 4-5)
- [ ] Actualizar config/hardware.cfg con mapeo de pines cruzado
- [ ] Implementar clase SmoothieBridge en C++
- [ ] Probar comunicación serial bidireccional
- [ ] Implementar pickup/place G-code macros
- [ ] Probar flujo completo: visión → G-code → feedback

#### Fase 4: Base de Datos y Reportes (Semanas 6-7)
- [ ] Población inicial de component_library
- [ ] Reportes automáticos (CSV/SQLite queries)
- [ ] Dashboard web simple (Flask o FastAPI)
- [ ] Alertas cuando failure_count > threshold
- [ ] Estadísticas de éxito/fracaso por tipo de componente

#### Fase 5: Optimización y Hardening (Semanas 8-10)
- [ ] Optimizar FPS (objetivo: 10-15 FPS)
- [ ] Reducir latencia serial (< 50ms)
- [ ] Implementar retry logic con backoff exponencial
- [ ] Agregar sistema de emergencia (M112 - emergency stop)
- [ ] Validar con hardware real (RPi + stepper drivers)
- [ ] Documentación completa del sistema integrado

### 7. Consideraciones Críticas

#### 7.1 Tiempo Real y Latencia

| Parámetro | Valor Recomendado | Justificación |
|-----------|------------------|---------------|
| **FPS visión** | 10-15 FPS | Suficiente para componentes estáticos |
| **Latencia serial** | < 50 ms | Control suave sin tirones |
| **Intervalo logging** | Cada detección | No impactar rendimiento |
| **Tiempo inferencia ML** | < 100 ms | TFLite optimizado para RPi |
| **Actualización BD** | Cada 10-20 detecciones | Writing en batch eficiente |

#### 7.2 Precisión y Tolerancia

- **Posición mm**: Basado en calibración real (no teórica)
- **Tolerancia posición**: 0.5-1.0 mm típicos para pick-and-place de componentes SMD
- **Ángulo**: 0-360° normalizado, precisión ±5° típico
- **Confianza ML**: Umbral ≥ 0.7 para auto-accept, < 0.3 → marcar "unknown"

#### 7.3 Seguridad

- **M112 (Emergency Stop)**: Detener todos los movimientos instantáneamente
- **Limits switches**: Verificar que endstops funcionen antes de operaciones críticas
- **Timeout operations**: Si Smoothieware no responde en 2s, abortar y loguear
- **Power fail safe**: Asegurar que steppers se desactiven (M18) en caso de fallo

### 8. Conclusión

La integración de nuestro proyecto OpenCV con Smoothieware crea un sistema completo de pick-and-place:

1. **Visión Artificial**: Detectar y clasificar componentes con OpenCV + ML
2. **Control Preciso**: Mover brazos stepper con Smoothieware
3. **Logging Completo**: Historial completo en SQLite
4. **Sincronización**: Comunicación bidireccional en tiempo real
5. **Escalabilidad**: Fácil agregar nuevos tipos de componentes

El código base en las ramas `opencv-image-processing` y `smoothie-integration` proporciona todos los cimientos necesarios. El siguiente paso lógico es implementar la Fase 1 (logging básico) y validar que el sistema captura y guarda datos correctamente antes de agregar la complejidad de la clasificación ML y la comunicación con hardware real.

---

## Referencias Cruzadas

- **PROMPT.md**: Especificación original del proyecto
- **docs/pick-and-place.md**: Configuración Smoothieware
- **docs/raspberry-pi-setup.md**: Setup de Raspberry Pi
- **opencv-image-processing**: Rama con detección mejorada
- **smoothie-integration**: Rama con arquitectura de integración

---
*Documento generado automáticamente a partir del análisis de todas las ramas del proyecto.*
*Última actualización: 2026-12-10*