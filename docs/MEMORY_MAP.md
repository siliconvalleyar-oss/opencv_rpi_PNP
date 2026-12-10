# Memory Map

## Mapas de Memoria

### Espacio de Direcciones

- `0x00000000 - 0x3FFFFFFF`: RAM principal
- `0x40000000 - 0x5FFFFFFF`: Periféricos de GPIO, SPI, I2C, etc.
- `0x60000000 - 0x7FFFFFFF`: Mapeo de periféricos (peripheral register mapping)

### Registros BCM2835

- `GPFSEL0-9`: Configuración de función de pin GPIO (offset 0x00-0x20)
- `GPSET0-1`: Set output pin (offset 0x1C-0x20)
- `GPCLR0-1`: Clear output pin (offset 0x28-0x2C)
- `GPLEV0`: Level of pin (offset 0x34)
- `SPI0_CS`: Control y status (offset 0x00)
- `SPI0_FIFO`: FIFO de datos (offset 0x04)
- `SPI0_CLK`: Clock divisor (offset 0x08)

### Distribución en el Código

- `include/core/Device_t.hpp`: Definición de mapeo de registros y constantes
- `config/hardware.cfg`: Configuración de pines y bus
- `src/engine/MotionCommander.cpp`: Implementación del envío de comandos