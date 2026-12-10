# Arquitectura del Sistema Pick-and-Place

## Flujo General

La aplicación sigue una arquitectura modular dividida en los siguientes componentes:

1. **Camera Module** - Captura de imágenes desde la cámara CSI o USB de Raspberry Pi
2. **OpenCV Processing** - Procesamiento de imágenes usando OpenCV (grises, umbralización, detección de contornos)
3. **ComponentDetector** - Detección de componentes y cálculo de ángulo de orientación
4. **MotionCommander** - Generación de comandos de corrección para la máquina
5. **bcm2835 Driver** - Control de hardware GPIO/SPI para comunicarse con la electrónica de la máquina
6. **Machine Hardware** - Electrónica de control, drivers de motores, Arduino/STM32

## Pipeline de Visión

```
Camera -> Captura de frame -> Preprocesamiento (desenfoque, umbralización HSV) -> 
findContours -> Seleccionar contorno mayor área -> minAreaRect -> 
calcular ángulo borde largo -> -> ComponentDetector (found, center, angle) -> 
MotionCommander -> bcm2835 GPIO/SPI -> Machine
```

## Componentes Principales

- **Device_t** (namespace Device): Bucle principal que coordina el trigger, captura, detección y comandos
- **VisionProcessor**: Maneja la inicialización de cámara y procesamiento OpenCV
- **ComponentDetector**: Detecta componentes y retorna found/center/angle
- **MotionCommander**: Envía comandos de corrección vía GPIO o SPI
- **Trigger System**: GPIO input que indica cuándo hay un componente sobre la cámara