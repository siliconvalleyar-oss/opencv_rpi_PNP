# Documentación de Hardware

## Conexión de Cámara

- **Cámara Oficial CSI**: Conectada al bus CSI de Raspberry Pi. Se asume que el módulo `bcm2835-v4l2` está cargado y el dispositivo aparece como `/dev/video0`.
- **Cámara USB**: Conectada a cualquier puerto USB. Funciona con `cv::VideoCapture` estándar.

## Pin de Trigger (GPIO Entrada)

- Un pin GPIO configurado como entrada que detecta el flanco ascendente
- Cuando el pin se activa, indica que el componente está sobre la cámara
- En el bucle `Device_t::run()`, se consulta el pin con `bcm2835_gpio_lev()`
- El pin debe definirse en `config/hardware.cfg`

## Pines GPIO/SPI para Comandos de Corrección

### Modo GPIO (Paso/Dirección)

- Pines de salida GPIO para generar pulsos de paso y direccionar según el signo del ángulo
- `bcm2835_gpio_write()` para generar pulsos
- Retardos con `bcm2835_delay()` entre pulsos
- Un pulso de `strobe` cuando el comando está listo

### Modo SPI

- Inicializar bus con `bcm2835_spi_begin()`
- Enviar bytes correspondientes al ángulo y la acción (girar, colocar, etc.)
- Configuración SPI: modo 0,0, 8 bits, orden MSB primero

## Configuración de Pines (config/hardware.cfg)

```
trigger_pin = 17
gpio_step_pin = 22
gpio_dir_pin = 23
spi_bus = 0
spi_device = 0
spi_speed = 1000000
pasos_por_grado = 0.088  # ejemplo: 11.36 grados por pulso
```

## Comunicación con la Máquina

- El ángulo detectado se usa para calcular el giro necesario
- Comando relativo: si el ángulo es -12.5°, se envía un comando de +12.5°
- La lógica de conversión debe estar comentada y ser ajustable mediante parámetros en `config.cfg`