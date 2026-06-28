# H3LIS331-demo

Demo de lectura del acelerómetro de alta g H3LIS331DL (±400 g, SPI) con STM32F401CC (BlackPill). Implementa driver SPI completo y cinemática MeltyBrain (RPM, ángulo de rotación) a partir de aceleración centrípeta.

## Stack tecnológico
- **Microcontrolador**: STM32F401CC (BlackPill, ARM Cortex-M4)
- **Framework**: libopencm3
- **Entorno**: PlatformIO
- **Lenguaje**: C11
- **Sensores**: H3LIS331DL (acelerómetro ±400 g, SPI)
- **Actuadores**: Ninguno (solo lectura de sensor)

## Estructura del repositorio
- `src/` — firmware (main, setup, h3lis driver, delay, usart)
- `include/` — headers (config, setup, h3lis, delay, usart)
- `docs/` — documentación técnica (MkDocs Material)
- `platformio.ini` — configuración de PlatformIO
- `openocd_reset.cfg` — script OpenOCD para reset

## Convenciones de código
- C11 con `stdint.h`, `stdbool.h`
- Nombres de funciones: `snake_case` con prefijo del módulo (`h3lis_`, `setup_`)
- Variables estáticas para estado interno del módulo
- Includes agrupados: estándar → libopencm3 → proyecto

## Documentación
- Usa `/doc-init` para regenerar la documentación desde cero
- Usa `/doc-review` para revisar cambios incrementales y actualizar known issues
- La documentación sigue el estándar OPRobots (MkDocs Material + estilo ZoroBot3)
- Despliegue en GitHub Pages (docs.oprobots.org) vía monorepo OPRobots/docs

## Notas
- El sensor se lee a 1000 Hz (sincronizado con el ODR) desde la ISR del SysTick
- La distancia sensor–eje (`MPU_SENSOR_OFFSET_M = 10 mm`) debe ajustarse al robot real
- Sin giróscopo: el ángulo integrado acumula deriva con el tiempo
- `H3LIS_DEVICE_ID` es `0x33` — verificar contra el silicio real (el datasheet indica `0x32`)
