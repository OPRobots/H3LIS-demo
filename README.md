# H3LIS331-demo

Demo de lectura del acelerómetro de alta g **H3LIS331DL** (±400 g, SPI) con el microcontrolador **STM32F401CC** (BlackPill), usando **libopencm3** y **PlatformIO**.

Implementa el driver SPI completo del sensor y las ecuaciones de cinemática necesarias para un robot de combate tipo **MeltyBrain**: estimación de RPM y seguimiento de ángulo de rotación a partir de la aceleración centrípeta medida.

## Hardware

### Conexiones

| Señal | STM32F401 pin | H3LIS331DL pin |
| ----- | ------------- | -------------- |
| VCC   | 3.3 V         | 1 – VDD        |
| SCK   | PA5           | 4 – SCL        |
| GND   | GND           | 5 – GND        |
| MOSI  | PA7           | 6 – SDI / SDA  |
| MISO  | PA6           | 7 – SDO        |
| CS    | PA0           | 8 – CS         |

**Debug USART1** (printf): PA9 → TX, PA10 → RX — 115200 baud, 8N1.  
**LED de actividad**: PC13 .

## Software

### Configuración SPI

SPI1 en **Modo 0** (CPOL = 0, CPHA = 0), compatible con H3LIS331DL en modo de 4 hilos.  
Velocidad: **5.25 MHz** (APB2 84 MHz ÷ 16). Límite máximo del sensor: 10 MHz.

### Inicialización y diagnóstico

```c
bool    h3lis_init(void);
uint8_t h3lis_who_am_i(void);
```

| Función          | Descripción                                                                                      |
| ---------------- | ------------------------------------------------------------------------------------------------ |
| `h3lis_init()`     | Verifica `WHO_AM_I`, configura `CTRL_REG1` y `CTRL_REG4`. Devuelve `true` si el sensor responde. |
| `h3lis_who_am_i()` | Lee el registro `0x0F`. Debe devolver `0x32` (o `0x33` en ciertos casos) si el sensor está conectado correctamente.          |

### Configuración del sensor

El sensor se inicializa con `h3lis_init()` escribiendo los siguientes registros:

| Registro    | Valor  | Configuración                                                        |
| ----------- | ------ | -------------------------------------------------------------------- |
| `CTRL_REG1` | `0x3F` | Modo normal · ODR = **1000 Hz** · Ejes X, Y, Z habilitados           |
| `CTRL_REG4` | `0xB0` | BDU = 1 (bloque hasta leer ambos bytes) · Little-endian · **±400 g** |

El **BDU** (_Block Data Update_) evita leer un byte alto de un ciclo y un byte bajo del siguiente cuando el sensor actualiza durante la lectura.

La salida es **16 bits en complemento a dos, justificados a la izquierda**: los 12 bits significativos ocupan las posiciones [15:4] y los 4 bits menos significativos siempre son cero.

### Actualización (llamar desde SysTick a 1 kHz)

```c
void h3lis_update(void);
```

`h3lis_update()` se llama desde `sys_tick_handler` a **1 kHz**, sincronizado con el ODR del sensor y realiza la siguiente secuencia: lectura SPI en ráfaga de 6 bytes → conversión a [g] → cálculo de $a_c$, $\omega$, RPM → integración y normalización de ángulo. El estado se guarda en una variable interna estática; se accede mediante los getters.

### Getters

```c
float h3lis_get_ax(void);            // Aceleración X  [g]
float h3lis_get_ay(void);            // Aceleración Y  [g]
float h3lis_get_az(void);            // Aceleración Z  [g]
float h3lis_get_a_centripetal(void); // Magnitud centrípeta sqrt(ax²+ay²)  [g]
float h3lis_get_rpm(void);           // RPM estimadas
float h3lis_get_angle_deg(void);     // Ángulo integrado [0, 360)  [°]
```

Todos los getters devuelven el valor calculado en la última llamada a `h3lis_update()`.

### Parámetros ajustables

Definidos en [`h3lis.h`](include/h3lis.h):

| Constante             | Valor por defecto | Descripción                                             |
| --------------------- | ----------------- | ------------------------------------------------------- |
| `MPU_SENSOR_OFFSET_M` | `0.010f` (10 mm)  | Distancia sensor–eje de rotación. **Ajustar al robot.** |
| `MPU_A_MIN_MS2`       | `0.5f`            | Umbral mínimo de $a_c$ para calcular $\omega$ y RPM     |

## Ecuaciones y cálculos

### 1. Conversión raw → aceleración [g]

La salida del registro es un entero con signo de 16 bits. Para fondo de escala ±400 g:

$$a_{[g]} = \text{raw}_{int16} \times \frac{400}{32768}$$

Dado que la salida está justificada a la izquierda (12 bits válidos desplazados 4 posiciones), esta fórmula directa sobre los 16 bits es equivalente a usar 12 bits con escala 400/2048.

### 2. Aceleración centrípeta en el plano XY

En un robot giratorio horizontal el eje de rotación es Z (vertical). Los ejes X e Y reciben la aceleración centrípeta del giro; Z recibe la gravedad.

$$a_c = \sqrt{a_x^2 + a_y^2} \quad [g]$$

### 3. Velocidad angular

La aceleración centrípeta relaciona la velocidad angular $\omega$ con la distancia $r$ entre el sensor y el eje de rotación:

$$a_c = \omega^2 \cdot r \quad \Rightarrow \quad \omega = \sqrt{\frac{a_c}{r}} \quad [\text{rad/s}]$$

donde $a_c$ se convierte a SI antes de operar:

$$a_{c,\,\text{SI}} = a_c \cdot g \quad [m/s^2], \qquad g = 9{,}80665\,m/s^2$$

El cálculo solo se realiza si $a_{c,\,\text{SI}} \geq 0{,}5\,m/s^2$ (umbral `MPU_A_MIN_MS2`) para evitar ruido en reposo.

El parámetro $r$ se configura en [`h3lis.h`](include/h3lis.h) como `MPU_SENSOR_OFFSET_M` (valor actual: **10 mm**). Debe ajustarse a la distancia real entre el sensor y el eje del robot.

### 4. RPM

$$\text{RPM} = \omega \cdot \frac{60}{2\pi}$$

### 5. Integración de ángulo

El ángulo de rotación se estima integrando numéricamente la velocidad angular con paso fijo $\Delta t = 1\,\text{ms}$:

$$\theta_n = \theta_{n-1} + \omega \cdot \Delta t$$

El resultado se normaliza al rango $[0,\,2\pi)$ tras cada actualización:

$$\theta = \theta \bmod 2\pi, \qquad \text{si } \theta < 0 \Rightarrow \theta \mathrel{+}= 2\pi$$

El ángulo en grados se obtiene como $\theta_° = \theta \cdot \dfrac{180}{\pi}$.

> [!NOTE]
> Sin giróscopo, el ángulo integrado acumula deriva con el tiempo. Esta estimación es suficiente para MeltyBrain en sesiones cortas; una implementación de producción combinaría este resultado con un giróscopo o con marcas de referencia externas.

### Ejemplo de uso

```c
// Verificación en main()
setup();
if (h3lis_who_am_i() != H3LIS_DEVICE_ID) {
    // error: sensor no detectado
}

// sys_tick_handler llama a h3lis_update() a 1 kHz automáticamente.
// El bucle principal solo consulta los getters:
while (true) {
    printf("RPM: %.1f  Ang: %.1f°  a_c: %.2fg\n",
           (double)h3lis_get_rpm(),
           (double)h3lis_get_angle_deg(),
           (double)h3lis_get_a_centripetal());
    delay(200);
}
```

## 📚 Documentación

- [Hardware](docs/01-hardware.md) — MCU, pinout, conexiones SPI, diagrama de bloques
- [Arquitectura Software](docs/02-software-architecture.md) — Bucle principal, ISR SysTick, flujo de datos, módulos
- [Sensores](docs/03-sensors.md) — Driver SPI del H3LIS331DL, mapa de registros, configuración
- [Cinemática](docs/04-kinematics.md) — Ecuaciones MeltyBrain: $a_c$, $\omega$, RPM, integración de ángulo
- [Problemas Conocidos](docs/05-known-issues.md) — 7 issues documentados (3 moderados, 4 leves)

## 🔧 Stack Tecnológico

| Componente | Tecnología |
|-----------|------------|
| **MCU** | STM32F401CC (ARM Cortex-M4, 84 MHz) |
| **Framework** | libopencm3 |
| **Build** | PlatformIO |
| **Lenguaje** | C11 |
| **Depuración** | ST-Link (SWD) + USART1 (printf) |
