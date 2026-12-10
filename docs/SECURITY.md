# Security

## Consideraciones de Seguridad

### Acceso GPIO

- Los pines GPIO de Raspberry Pi tienen acceso directo al hardware
- Evitar configuraciones que puedan dañar la maquinaria conectada
- Verificar todos los niveles de voltaje antes de conectar dispositivos

### SPI e I2C

- Verificar que el bus SPI no esté siendo usado por otros dispositivos simultáneamente
- Aislar la comunicación si hay equipos críticos conectados
- Revisar los pines de Chip Select (CS) para evitar conflictos

### Código

- No hay manejo de credenciales en esta versión
- Todas las configuraciones son locales en `config/`
- No se almacenan datos sensibles en el código fuente