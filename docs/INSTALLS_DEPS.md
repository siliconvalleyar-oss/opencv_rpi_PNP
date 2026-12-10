# Install Dependencies

## Script de Instalación de Dependencias

El script `scripts/install_deps.sh` instala todas las dependencias necesarias:

### Sistemas Operativos Compatibles

- Raspberry Pi OS 32-bit
- Raspberry Pi OS 64-bit
- Ubuntu Server (arm64 / amd64)

### Paquetes Instalados

#### bcm2835

Opción A (automática):
```bash
sudo apt-get install libbcm2835-dev
```

Opción B (desde fuente):
```bash
git clone https://github.com/microosbce/bcm2835.git
cd bcm2835
sudo ./configure
sudo make
sudo make install
```

#### OpenCV

```bash
sudo apt-get install libopencv-dev
sudo apt-get install v4l-utils
```

#### Herramientas de Desarrollo

```bash
sudo apt-get install g++
sudo apt-get install make
sudo apt-get install git
sudo apt-get install cmake
```

#### Dependencias Adicionales

```bash
sudo apt-get install libjpeg-dev libtiff-dev libpng-dev
sudo apt-get install libjasper-dev libavcode-dev libavformat-dev libswscale-dev
sudo apt-get install libv4l-dev
sudo apt-get install qt5-default libgtk-3-dev
```