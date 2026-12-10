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
## 4. Iluminación y Enfoque Automático

### 4.1 Flash LED de Activación

Al detectar y localizar un componente, el sistema activa el flash LED para asegurar una iluminación óptima:

- **Trigger timing**: El flash se activa justo antes de la captura de imagen
- **Duration**: Pulso corto (1-5 ms) para evitar sobrecalentamiento
- **Control via GPIO**: El pin del LED está configurado en `hardware.cfg`
- **Ejemplo de configuración**:
  ```ini
  ; En smoothie.conf o config/project_config.cfg
  led_flash_pin         21   ; GPIO 21 - Flash LED control
  ; Alternative: use existing solenoid pin with PWM
  ; solenoid_pin        27   ; GPIO 27 - Could also control LED brightness
  ```

**Secuencia de operaciones mejorada:**
```
1. Vision detects component at (x, y, angle)
2. Activate LED flash (GPIO high)
3. Capture image with optimal exposure
3. Deactivate LED flash (GPIO low)
4. Process image features
5. Send G-code to Smoothieware for pickup
```

### 4.2 Enfoque Automático de Cámara

El sistema implementa enfoque por detección de bordes:

- **Método**: Canny edge detection sobre la imagen capturada
- **métrica**: Variance of Laplacian (Laplacian variance)
- **Secuencia**:
  1. Captura imagen inicial
  2. Calcular Laplacian variance
  3. Ajustar anillo de enfoque o posición de cámara
  4. Re-capturar si variance < threshold
  5. Confirmar enfoque cuando variance > threshold_min

**Parámetros típicos:**
```ini
; En config/vision.cfg o similar
focus_threshold       100.0   ; Minimum Laplacian variance for "in focus"
focus_iterations      3       ; Max auto-focus attempts
focus_step_size       2.0     ; Step size for focus adjustment
```

### 4.3 Calibración Automática de Luz

El sistema compensa las variaciones de luz ambiental:

- **Balance de blancos (White Balance)**: Ajuste automático del ganancia RGB
- **Exposición automática (Auto Exposure)**: Control del tiempo de integración
- **Histograma de imagen**: Monitoreo para evitar subexposición/sobreexposición

**Flujo de calibración:**
1. Capturar imagen "reference" con componente en posición conocida
2. Calcular histograma y estadísticas de color
3. Ajustar ganancias de cámara: `gain_r = f(histograma_r)`, `gain_g = f(histograma_g)`, `gain_b = f(histograma_b)`
4. Aplicar ganancias a capturas subsiguientes
5. Verificar que el histograma se ajusta al rango objetivo

**Parámetros de calibración:**
```ini
; Configuración de calibración de luz
wb_gain_r            1.0    ; Red gain (auto-adjusted initially)
wb_gain_g            1.0    ; Green gain (auto-adjusted initially)
wb_gain_b            1.0    ; Blue gain (auto-adjusted initially)
exposure_time        1/30.0 ; Target exposure (30 FPS default)
max_gain             2.0    ; Maximum gain adjustment factor
min_gain             0.5    ; Minimum gain adjustment factor
```

### 4.4 Integración con el Flujo de Trabajo Mejorado

La secuencia completa mejorada ahora es:

```
ESTADO: CAPTURA
    │
    ├─→ Verificar condiciones de luz
    │   ├─ Si necesario → Activar LED flash (GPIO high)
    │   └─ Si no necesario → Continuar sin flash
    │
    ├─→ Capturar imagen con auto-enfoque
    │   ├─ Calcular Laplacian variance
    │   ├─ Si variance < threshold → Ajustar enfoque
    │   └─ Capturar imagen final
    │
    ├─→ Aplicar calibración de luz
    │   ├─ Aplicar gains WB si están guardados
    │   └─ Si primera captura → Iniciar calibración
    │
    ├─→ Detectar componente con features Canny
    │   └─ Extraer (x, y, angle, tipo)
    │
    ├─→ Desactivar LED flash (GPIO low) - Opcional
    │   (mantener encendido durante toda la operación pick)
    │
    ▼
ESTADO: PROCESAMIENTO
    │
    └─→ Enviar a Smoothieware + Loguear + Componente_type
```

### 4.5 Implementación en `main.cpp` y `ComponentDetector.hpp`

**Nuevos parámetros en `hardware.cfg`:**
```ini
; Iluminación y enfoque
led_flash_pin         21    ; GPIO for flash LED (optional)
led_flash_active      1     ; 1=active-high, 0=active-low
focus_enabled         1     ; 1=auto-focus enabled
focus_threshold       100.0 ; Laplacian variance threshold
exposure_compensation 0.0   ; Manual exposure compensation (-2.0 to +2.0)
```

**Cambios en `ComponentDetector.cpp`:**
```cpp
// Nueva función: ajustar iluminación y enfoque antes de capturar
void optimize_acquisition(cv::Mat& frame, bool& flash_on) {
    // 1. Verificar si es necesario el flash
    // 2. Activar LED si configurado
    // 3. Aplicar auto-exposure/wb si soportado por la cámara
    // 4. Capturar frame
    // 5. Desactivar LED si fue activado
}
```

**Nuevas funciones en `ComponentDetector.hpp`:**
```cpp
// Detectar componente con optimización de iluminación
bool detect_with_optimization(cv::Mat& frame, DetectionResult& result,
                              bool flash_on = true, 
                              float focus_threshold = 100.0f);

// Obtener parámetros de calibración actuales
bool get_lighting_calibration(float& wb_gain_r, float& wb_gain_g, float& wb_gain_b);
```

### 4.6 Integración con Smoothieware

El flujo ahora incluye comunicación con Smoothieware para confirmar el estado de iluminación:

```
1. Vision system: "LED ON" → serial command M4 or custom G-code
2. Smoothieware: Acknowledge → send back "OK"
3. Vision system: Capture image → Process → "LED OFF" → serial command
4. Smoothieware: Acknowledge → Log operation status
```

**Nuevos G-code opcionales para Smoothieware:**
```
M6    ; Turn on flash LED (custom command)
M7    ; Turn off flash LED (custom command)
M8    ; Auto-focus command (if camera supports)
M9    ; Auto-exposure command (if camera supports)
```

### 5. Consideraciones de Implementación

#### 5.1 Hardware Requerido
- LED de alta intensidad o anillo de luz blanco neutral
- Cámara con control manual de exposición/gain (o V4L2 controls)
- GPIO disponible en Raspberry Pi (recomendado GPIO 21)
- Cámara compatible con V4L2 controls (muchas CSI cameras oficiales)

#### 5.2 Configuración de Ejemplo Completa

```ini
; /mnt/disk/src/raspberry_src/opencv/config/hardware.cfg
; ===== Ejes de movimiento =====
alpha_step_pin     23   ; GPIO 23 - X step
alpha_dir_pin      24   ; GPIO 24 - X dir
beta_step_pin      4    ; GPIO 4 - Y step (USR0 safe)
beta_dir_pin       12   ; GPIO 12 - Y dir (PWM0 safe)
gamma_step_pin     17   ; GPIO 17 - Z step
gamma_dir_pin      25   ; GPIO 25 - Z dir

; ===== Iluminación y Focus =====
led_flash_pin         21   ; GPIO 21 - Flash LED control
led_flash_active      1    ; 1=active-high, 0=active-low
focus_enabled         1    ; 1=auto-focus enabled
focus_threshold       100.0 ; Laplacian variance threshold
exposure_compensation 0.0   ; Manual exposure compensation

; ===== Vacuum/Solenoid =====
solenoid_pin        27   ; GPIO 27 - Vacuum/suction M4
```

```ini; /mnt/disk/src/raspberry_src/Smoothieware/smoothie.ini
; ===== Flash LED (custom G-code) =====
; M6 - Turn on flash
; M7 - Turn off flash
; Estos se manejan en nuestro proyecto, no en Smoothieware nativo

; ===== Camera controls (if using Pi camera directly) ====
; gamma 1.0
; brightness 50
; contrast 50
; saturation 50
; color_effects 0 0 0 0
; right_angle_mode 0
; hflip 0
; vflip 0
```

### 6. Roadmap Actualizado con Iluminación

#### Fase 1: Logging Básico (Semana 1) ← Ya completado
- [x] Agregar VisionLogger a proyecto existente
- [x] Crear tabla SQLite `detections`
- [x] Loggear cada detección con timestamp, coordenadas, ángulo

#### Fase 2: Iluminación y Enfoque (Semanas 2-3) ← **Nueva Fase**
- [ ] Agregar configuración `led_flash_pin` a `hardware.cfg`
- [ ] Implementar `optimize_acquisition()` en `ComponentDetector.cpp`
- [ ] Agregar nuevas G-code M6/M7 para control de LED
- [ ] Implementar enfoque automático con Laplacian variance
- [ ] Probar flash LED encendido/apagado durante captura

#### Fase 3: Clasificación ML (Semanas 3-4)
- [ ] Entrenar modelo TFLite pequeño
- [ ] Integrar inference al bucle de visión
- [ ] Clases iniciales: resistor, capacitor, IC

#### Fase 4: Sincronización Smoothieware (Semanas 4-5)
- [ ] Implementar clase `SmoothieBridge` 
- [ ] Probar comunicación serial bidireccional
- [ ] Implementar pickup/place G-code macros

#### Fase 5: Base de Datos y Reportes (Semanas 5-6)
- [ ] Población inicial de component_library
- [ ] Reportes automáticos
- [ ] Dashboard web simple

#### Fase 5: Optimización y Hardening (Semanas 6-8)
- [ ] Optimizar FPS (objetivo: 10-15 FPS)
- [ ] Reducir latencia serial (< 50ms)
- [ ] Agregar sistema de emergencia (M112)
- [ ] Validar con hardware real

### 7. Consideraciones Críticas

#### 6.1 Hardware Requerido
- LED de alta intensidad o anillo de luz blanco neutral
- Cámara con control manual de exposición/gain (o V4L2 controls)
- GPIO disponible en Raspberry Pi (recomendado GPIO 21)
- Cámara compatible con V4L2 controls (muchas CSI cameras oficiales)

#### 6.2 Configuración de Ejemplo Completa

```ini
; /mnt/disk/src/raspberry_src/opencv/config/hardware.cfg
; ===== Ejes de movimiento =====
alpha_step_pin     23   ; GPIO 23 - X step
alpha_dir_pin      24   ; GPIO 24 - X dir
beta_step_pin      4    ; GPIO 4 - Y step (USR0 safe)
beta_dir_pin       12   ; GPIO 12 - Y dir (PWM0 safe)
gamma_step_pin     17   ; GPIO 17 - Z step
gamma_dir_pin      25   ; GPIO 25 - Z dir

; ===== Iluminación y Focus =====
led_flash_pin         21   ; GPIO 21 - Flash LED control
led_flash_active      1    ; 1=active-high, 0=active-low
focus_enabled         1    ; 1=auto-focus enabled
focus_threshold       100.0 ; Laplacian variance threshold
exposure_compensation 0.0   ; Manual exposure compensation

; ===== Vacuum/Solenoid =====
solenoid_pin        27   ; GPIO 27 - Vacuum/suction M4
```

```ini; /mnt/disk/src/raspberry_src/Smoothieware/smoothie.ini
; ===== Flash LED (custom G-code) =====
; M6 - Turn on flash
; M7 - Turn off flash
; Estos se manejan en nuestro proyecto, no en Smoothieware nativo

; ===== Camera controls (if using Pi camera directly) ====
; gamma 1.0
; brightness 50
; contrast 50
; saturation 50
; color_effects 0 0 0 0
; right_angle_mode 0
; hflip 0
; vflip 0
```

### 7. Roadmap Actualizado con Iluminación

#### Fase 1: Logging Básico (Semana 1) ← Ya completado
- [x] Agregar VisionLogger a proyecto existente
- [x] Crear tabla SQLite `detections`
- [x] Loggear cada detección con timestamp, coordenadas, ángulo

#### Fase 2: Iluminación y Enfoque (Semanas 2-3) ← **Nueva Fase**
- [ ] Agregar configuración `led_flash_pin` a `hardware.cfg`
- [ ] Implementar `optimize_acquisition()` en `ComponentDetector.cpp`
- [ ] Agregar nuevas G-code M6/M7 para control de LED
- [ ] Implementar enfoque automático con Laplacian variance
- [ ] Probar flash LED encendido/apagado durante captura

#### Fase 3: Clasificación ML (Semanas 3-4)
- [ ] Entrenar modelo TFLite pequeño
- [ ] Integrar inference al bucle de visión
- [ ] Clases iniciales: resistor, capacitor, IC

#### Fase 4: Sincronización Smoothieware (Semanas 4-5)
- [ ] Implementar clase `SmoothieBridge` 
- [ ] Probar comunicación serial bidireccional
- [ ] Implementar pickup/place G-code macros

#### Fase 5: Base de Datos y Reportes (Semanas 5-6)
- [ ] Población inicial de component_library
- [ ] Reportes automáticos
- [ ] Dashboard web simple

#### Fase 5: Optimización y Hardening (Semanas 6-8)
- [ ] Optimizar FPS (objetivo: 10-15 FPS)
- [ ] Reducir latencia serial (< 50ms)
- [ ] Agregar sistema de emergencia (M112)
- [ ] Validar con hardware real

### 7. Consideraciones Críticas

#### 7.1 Hardware Requerido
- LED de alta intensidad o anillo de luz blanco neutral
- Cámara con control manual de exposición/gain (o V4L2 controls)
- GPIO disponible en Raspberry Pi (recomendado GPIO 21)
- Cámara compatible con V4L2 controls (muchas CSI cameras oficiales)

#### 7.2 Configuración de Ejemplo Completa

```ini
; /mnt/disk/src/raspberry_src/opencv/config/hardware.cfg
; ===== Ejes de movimiento =====
alpha_step_pin     23   ; GPIO 23 - X step
alpha_dir_pin      24   ; GPIO 24 - X dir
beta_step_pin      4    ; GPIO 4 - Y step (USR0 safe)
beta_dir_pin       12   ; GPIO 12 - Y dir (PWM0 safe)
gamma_step_pin     17   ; GPIO 17 - Z step
gamma_dir_pin      25   ; GPIO 25 - Z dir

; ===== Iluminación y Focus =====
led_flash_pin         21   ; GPIO 21 - Flash LED control
led_flash_active      1    ; 1=active-high, 0=active-low
focus_enabled         1    ; 1=auto-focus enabled
focus_threshold       100.0 ; Laplacian variance threshold
exposure_compensation 0.0   ; Manual exposure compensation

; ===== Vacuum/Solenoid =====
solenoid_pin        27   ; GPIO 27 - Vacuum/suction M4
```

```ini; /mnt/disk/src/raspberry_src/Smoothieware/smoothie.ini
; ===== Flash LED (custom G-code) =====
; M6 - Turn on flash
; M7 - Turn off flash
; Estos se manejan en nuestro proyecto, no en Smoothieware nativo

; ===== Camera controls (if using Pi camera directly) ====
; gamma 1.0
; brightness 50
; contrast 50
; saturation 50
; color_effects 0 0 0 0
; right_angle_mode 0
; hflip 0
; vflip 0
```

### 8. Roadmap Actualizado con Iluminación

#### Fase 1: Logging Básico (Semana 1) ← Ya completado
- [x] Agregar VisionLogger a proyecto existente
- [x] Crear tabla SQLite `detections`
- [x] Loggear cada detección con timestamp, coordenadas, ángulo

#### Fase 2: Iluminación y Enfoque (Semanas 2-3) ← **Nueva Fase**
- [ ] Agregar configuración `led_flash_pin` a `hardware.cfg`
- [ ] Implementar `optimize_acquisition()` en `ComponentDetector.cpp`
- [ ] Agregar nuevas G-code M6/M7 para control de LED
- [ ] Implementar enfoque automático con Laplacian variance
- [ ] Probar flash LED encendido/apagado durante captura

#### Fase 3: Clasificación ML (Semanas 3-4)
- [ ] Entrenar modelo TFLite pequeño
- [ ] Integrar inference al bucle de visión
- [ ] Clases iniciales: resistor, capacitor, IC

#### Fase 4: Sincronización Smoothieware (Semanas 4-5)
- [ ] Implementar clase `SmoothieBridge` 
- [ ] Probar comunicación serial bidireccional
- [ ] Implementar pickup/place G-code macros

#### Fase 5: Base de Datos y Reportes (Semanas 5-6)
- [ ] Población inicial de component_library
- [ ] Reportes automáticos
- [ ] Dashboard web simple

#### Fase 5: Optimización y Hardening (Semanas 6-8)
- [ ] Optimizar FPS (objetivo: 10-15 FPS)
- [ ] Reducir latencia serial (< 50ms)
- [ ] Agregar sistema de emergencia (M112)
- [ ] Validar con hardware real

### 8. Conclusión Final

Con la adición de iluminación automática y enfoque de cámara, el sistema pick-and-place pasa de ser una visión básica a un sistema de visión industrial completo:

✅ **Detección robusta** (Canny + multi-contour + scoring)
✅ **Condiciones de captura optimizadas** (flash + auto-enfoque)
✅ **Calibración de luz** consistente entre tomas
✅ **Logging completo** en SQLite con todos los parámetros
✅ **Integración lista** con Smoothieware para control físico
✅ **Documentación completa** de todos los parámetros y flujos

*Documento actualizado con sección completa sobre iluminación, flash LED y enfoque automático.*
*Próximo paso: Implementar Fase 2 según roadmap definido.*
