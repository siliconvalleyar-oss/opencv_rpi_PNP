# Guía de Uso

## Compilación

```bash
make
```

## Ejecución con versión

```bash
./bin/App --version
# Salida: App v1.2.3
```

## Ejecución Normal

```bash
./bin/App
```

La aplicación esperará a que active el señal de trigger (GPIO) antes de capturar y procesar cada imagen. Esto evita procesar imágenes vacías cuando no hay componente sobre la cámara.

## Flujo de Operación

1. Ejecutar la aplicación: `./bin/App`
2. La cámara se inicializa y esperará una señal de trigger
3. Cuando el componente llegue a la posición de la cámara, activar el sensor de trigger (flanco ascendente)
4. La aplicación capturá un fotograma, detectará el componente y calculará su ángulo
5. Se enviará un comando de corrección a la máquina para alinear el componente
6. El proceso se repetirá para cada nuevo componente

## Opciones de Línea de Comandos

- `./bin/App --version`: Muestra la versión de la aplicación y termina
- `./bin/App --help`: (futuro) Muestra ayuda de línea de comandos

## Salida en Consola

Al iniciar, muestra: `App v1.2.3` (version desde archivo VERSION compilado en el binario)
Durante la ejecución, muestra el estado del trigger, si se encontró un componente y el ángulo calculado.
En la pantalla OLED (opcional) se muestra información visual de la detección.