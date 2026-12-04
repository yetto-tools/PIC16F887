# OLED SSD1306 128x64 por I2C con PIC16F887

Demo en C (XC8) que muestra texto, figuras e imágenes en una pantalla OLED SSD1306 por I2C. No usa framebuffer completo: la escena se redibuja en 16 trozos de 64 bytes.

## Fotos y video

> **Estas capturas son anteriores a la corrección** del fallo de XC8 (ver [Aviso sobre XC8](#aviso-sobre-xc8)): por eso las letras salen cambiadas y las imágenes repetidas. La corrección está comprobada en emulador y falta verificarla en la placa.

| Figuras | Texto | Líneas | `bank` | `house` |
|---|---|---|---|---|
| ![Figuras](docs/img/1.jpg) | ![Texto](docs/img/2.jpg) | ![Líneas](docs/img/3.jpg) | ![Imagen bank](docs/img/4.jpg) | ![Imagen house](docs/img/5.jpg) |

![Demostración en la protoboard](docs/img/demo.gif)

[Ver el video (MP4, sin audio)](docs/img/demo.mp4)

## Componentes

| Cantidad | Componente | Notas |
|---|---|---|
| 1 | PIC16F887 (DIP-40) | Oscilador interno a 8 MHz, no necesita cristal |
| 1 | OLED SSD1306 128x64 I2C | Módulo de 4 pines: GND, VCC, SCL, SDA. Dirección `0x3C` |
| 1 | LED + resistencia de 330 Ω | Indicador en RB0 |
| 1 | Resistencia de 10 kΩ | Pull-up de MCLR |
| 2 | Condensadores de 100 nF | Desacoplo, uno junto a cada par VDD/VSS |
| 2 | Resistencias de 4,7 kΩ | Pull-up de SCL y SDA, **solo si** el módulo no las trae |
| 1 | Fuente de 5 V | El brown-out está fijado en 4,0 V: con 3,3 V el PIC no arranca |
| 1 | Programador ICSP (p. ej. PICkit) | |

## Conexiones

![Diagrama de montaje del PIC16F887 con el OLED SSD1306](docs/montaje-oled.svg)

El diagrama es una propuesta de montaje, no una foto de la placa. El OLED se dibuja con los pines en el orden `GND VCC SCL SDA`; si usas otro módulo, sigue los nombres impresos, porque algunos intercambian VCC y GND.

### Pantalla OLED

| Pin del OLED | Conectar a | Pin físico del PIC (DIP-40) |
|---|---|---|
| GND | GND | 12 o 31 |
| VCC | +5 V (comprueba que tu módulo lo admita) | — |
| SCL | RC3 / SCL | 18 |
| SDA | RC4 / SDA | 23 |

### PIC16F887

| Pin físico | Nombre | Conexión |
|---|---|---|
| 1 | MCLR/VPP | 10 kΩ a +5 V (y VPP del programador) |
| 11, 32 | VDD | +5 V, con 100 nF a GND |
| 12, 31 | VSS | GND |
| 18 | RC3 | SCL del OLED |
| 23 | RC4 | SDA del OLED |
| 33 | RB0 | Resistencia de 330 Ω → ánodo del LED; cátodo a GND |

### Programador ICSP

| Señal | Pin físico del PIC |
|---|---|
| VPP / MCLR | 1 |
| VDD | 11 o 32 |
| VSS | 12 o 31 |
| PGD (ICSPDAT) | 40 (RB7) |
| PGC (ICSPCLK) | 39 (RB6) |

### Esquema

```
                    PIC16F887                      OLED SSD1306
   +5V --[10k]--> 1  MCLR
   +5V ---------> 11, 32  VDD            +5V ----> VCC
   GND ---------> 12, 31  VSS            GND ----> GND
                  18  RC3/SCL ---------------------> SCL
                  23  RC4/SDA <--------------------> SDA
                  33  RB0 --[330]--|>|-- GND
```

## Compilar y grabar

El proyecto está configurado para PyxPic (`pyxpic.toml`) y compila con XC8. El ensamblador y el `.hex` generados quedan en `build/`. Graba el `.hex` recién compilado con tu programador.

## Qué hace el programa

Repite estas 5 pantallas:

1. Título `PIC16F887` con un rectángulo, un círculo, un triángulo y un cuadrado relleno.
2. Prueba de texto: fuente 6x8, texto invertido y fuente 4x6.
3. Abanico de líneas.
4. Imagen `bank`.
5. Imagen `house`.

El LED de RB0 cambia de estado entre pantallas. Si **parpadea rápido**, la pantalla no responde: revisa alimentación, SCL, SDA y dirección. Para un módulo en `0x3D`, cambia `SSD1306_ADDR` a `0x7A` en `i2c_ssd1306.h`.

## Archivos

| Archivo | Contenido |
|---|---|
| `main.c` | Configuración del PIC y demo |
| `i2c_ssd1306.c` / `.h` | Driver I2C y funciones de dibujo y texto |
| `fonts.h` | Fuentes `SMALL_FONTS` (6x8) y `TINY_FONTS` (4x6) |
| `sprites.h` | Imágenes de 1024 bytes |

## Créditos

La API y las fuentes se basan en la librería SSD1306 de xpress_embedo, modificada por Pedro Sánchez Ramírez (@MrChunckuee).

## Aviso sobre XC8

Con XC8 v3.10 y v4.00, el código generado para leer tablas en flash de más de 256 bytes perdía el byte alto de la dirección: las letras salían cambiadas y las imágenes repetidas. `OLED_Image` y `OLED_Write` lo esquivan avanzando el puntero en pasos pequeños.

**No sustituyas esos bucles** por `image + tile_page * OLED_WIDTH` ni por `font[indice]` sin volver a probar en la pantalla.
