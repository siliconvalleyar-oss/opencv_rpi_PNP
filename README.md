# Vision Pick-and-Place Raspberry Pi

Proyecto C++ para Raspberry Pi que combina OpenCV para visión artificial y bcm2835 para control de hardware GPIO/SPI/I2C. Modulo de vision para una máquina pick-and-place: capturar imágenes, detectar componentes, calcular su ángulo de orientación y enviar comandos de corrección.

## Requisitos

- Raspberry Pi (compatible con 32 y 64 bits)
- Raspberry Pi OS (32-bit o 64-bit)
- Cámara CSI oficial o USB compatible
- Módulo `bcm2835-v4l2` cargado (para cámara CSI)
- Librerías: OpenCV, bcm2835, g++, make, git

## Componentes

- **OpenCV**: Procesamiento de imágenes y detección de componentes
- **bcm2835**: Control de GPIO, SPI e I2C para hardware
- **Makefile**: Compilación y construcción
- **Scripts**: Instalación y configuración

## Compilación e Instalación

### 1. Instalar dependencias

Ejecutar el script de instalación:

```bash
scripts/install_deps.sh
```

Este script instala:
- bcm2835 (descargando y compilando desde fuente oficial o usando apt)
- OpenCV con libopencv-dev y dependencias de video
- g++, make, git y otras dependencias necesarias

### 2. Compilar el proyecto

```bash
make
```

El binario se generará en `bin/App`.

### 3. Ejecutar la aplicación

```bash
./bin/App
```

## Compatibilidad

- Compatible con Raspberry Pi de 32 bits y 64 bits
- El Makefile detecta automáticamente la arquitectura y aplica los flags adecuados
- La versión se compila en tiempo de compilación usando `-DVERSION="..."`

## Versión

- La versión se muestra al iniciar: `App v1.2.3`
- También disponible con `./bin/App --version`
- El número de versión se lee del archivo `VERSION` en tiempo de compilación

## Configuración de Repositorio Git

- Ejecutar `scripts/setup_git.sh` para configurar automáticamente
- O seguir los pasos manuales:
  ```bash
  git init
  git add .
  git commit -m "Initial commit"
  # Luego configurar remote y push manualmente
  ```

## Estructura del Proyecto

```
bin/        - Ejecutable App
config/     - Parámetros de visión y hardware
docs/       - Documentación detallada
include/    - Archivos cabecera C++
scripts/    - Scripts de instalación y setup
src/        - Código fuente C++
VERSION     - Número de versión
```