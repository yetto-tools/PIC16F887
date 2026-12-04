#include <xc.h>
#include <string.h>
#include "i2c_ssd1306.h"
#include "fonts.h"

// 520 = "funcion nunca llamada": normal en una libreria
#pragma warning disable 520

#define _XTAL_FREQ 8000000
#define TILE 64

static uint8_t buf[TILE];       // trozo actual: 64 columnas x 8 filas
static uint8_t tile_x, tile_page;
static uint8_t i2c_error;

static const uint8_t *font;
static uint8_t font_w, font_h, font_first, font_count, font_inverted;

static const uint8_t init_cmds[] = {
    0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x00, 0xA1,
    0xC8, 0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0x2E
};

// ---- I2C (MSSP maestro) ----
// Con limite de espera: un bus mal cableado no deja colgado el programa.
static void i2c_wait(void) {
    uint16_t n = 2000;
    while (!PIR1bits.SSPIF) {
        if (--n == 0) { i2c_error = 1; break; }
    }
    PIR1bits.SSPIF = 0;
}

static void i2c_write(uint8_t b) {
    SSPBUF = b;
    i2c_wait();
    if (SSPCON2bits.ACKSTAT) i2c_error = 1;
}

static void i2c_stop(void) { SSPCON2bits.PEN = 1; i2c_wait(); }

// control: 0x00 = comandos, 0x40 = datos
static void i2c_begin(uint8_t control) {
    SSPCON2bits.SEN = 1;
    i2c_wait();
    i2c_write(SSD1306_ADDR);
    i2c_write(control);
}

static void command(uint8_t c) {
    i2c_begin(0x00);
    i2c_write(c);
    i2c_stop();
}

// ---- Control de la pantalla ----
uint8_t OLED_Init(void) {
    uint8_t i;
    TRISCbits.TRISC3 = 1;
    TRISCbits.TRISC4 = 1;
    SSPCON = 0x00;              // reinicia el modulo si hubo un fallo previo
    SSPSTAT = 0x00;
    SSPADD = 4;                 // 400 kHz con Fosc = 8 MHz
    SSPCON = 0x28;              // SSPEN, maestro I2C
    SSPCON2 = 0x00;
    PIR1bits.SSPIF = 0;
    __delay_ms(100);

    i2c_error = 0;
    i2c_begin(0x00);
    for (i = 0; i < sizeof init_cmds; i++) i2c_write(init_cmds[i]);
    i2c_stop();
    if (i2c_error) return 0;

    OLED_SetFont(SMALL_FONTS);
    OLED_ClearDisplay();
    tile_x = 0;
    tile_page = 0;
    while (OLED_Update());      // borra la GDDRAM antes de encender
    command(0xAF);
    return 1;
}

uint8_t OLED_Update(void) {
    uint8_t i;
    i2c_begin(0x00);            // ventana: 64 columnas de una pagina
    i2c_write(0x21); i2c_write(tile_x); i2c_write(tile_x + TILE - 1);
    i2c_write(0x22); i2c_write(tile_page); i2c_write(tile_page);
    i2c_stop();

    i2c_begin(0x40);
    for (i = 0; i < TILE; i++) {
        i2c_write(buf[i]);
        buf[i] = 0;
    }
    i2c_stop();

    tile_x += TILE;
    if (tile_x >= OLED_WIDTH) {
        tile_x = 0;
        tile_page = (tile_page + 1) & 7;
        if (tile_page == 0) return 0;
    }
    return 1;
}

uint8_t OLED_Width(void)  { return OLED_WIDTH; }
uint8_t OLED_Height(void) { return OLED_HEIGHT; }

void OLED_SetContrast(uint8_t contrast) {
    i2c_begin(0x00);
    i2c_write(0x81);
    i2c_write(contrast);
    i2c_stop();
}

void OLED_InvertDisplay(uint8_t value) { command(value ? 0xA7 : 0xA6); }

// ---- Dibujo (solo afecta al trozo actual) ----
void OLED_ClearDisplay(void) { memset(buf, 0x00, TILE); }
void OLED_FillDisplay(void)  { memset(buf, 0xFF, TILE); }

static void apply(uint8_t col, uint8_t mask, uint8_t color) {
    if (color == WHITE)        buf[col] |= mask;
    else if (color == BLACK)   buf[col] &= (uint8_t)~mask;
    else                       buf[col] ^= mask;
}

void OLED_DrawPixel(int16_t x, int16_t y, uint8_t color) {
    uint16_t col = (uint16_t)(x - tile_x);          // negativos quedan enormes
    uint16_t row = (uint16_t)(y - tile_page * 8);
    if (col < TILE && row < 8)
        apply((uint8_t)col, (uint8_t)(1 << row), color);
}

// Recorta al trozo y escribe columnas completas: mucho mas rapido que por pixel.
// Las lineas H/V y el relleno usan esta funcion.
void OLED_FillRectangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t color) {
    int16_t t, top = tile_page * 8;
    uint8_t col, last, mask;
    if (x1 > x2) { t = x1; x1 = x2; x2 = t; }
    if (y1 > y2) { t = y1; y1 = y2; y2 = t; }

    x1 -= tile_x; x2 -= tile_x;
    y1 -= top;    y2 -= top;
    if (x2 < 0 || x1 >= TILE || y2 < 0 || y1 > 7) return;
    if (x1 < 0) x1 = 0;
    if (x2 >= TILE) x2 = TILE - 1;
    if (y1 < 0) y1 = 0;
    if (y2 > 7) y2 = 7;

    mask = (uint8_t)((0xFF << y1) & (0xFF >> (7 - y2)));
    last = (uint8_t)x2;
    for (col = (uint8_t)x1; col <= last; col++) apply(col, mask, color);
}

void OLED_H_Line(int16_t x_start, int16_t x_end, int16_t y, uint8_t color) {
    OLED_FillRectangle(x_start, y, x_end, y, color);
}

void OLED_V_Line(int16_t y_start, int16_t y_end, int16_t x, uint8_t color) {
    OLED_FillRectangle(x, y_start, x, y_end, color);
}

void OLED_Rectangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t color) {
    OLED_H_Line(x1, x2, y1, color);
    OLED_H_Line(x1, x2, y2, color);
    OLED_V_Line(y1, y2, x1, color);
    OLED_V_Line(y1, y2, x2, color);
}

void OLED_Line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color) {
    int16_t dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int16_t dy = y1 > y0 ? y0 - y1 : y1 - y0;       // negativo
    int16_t err = dx + dy, e2;
    for (;;) {
        OLED_DrawPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; if (x1 > x0) x0++; else x0--; }
        if (e2 <= dx) { err += dx; if (y1 > y0) y0++; else y0--; }
    }
}

void OLED_Triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t color) {
    OLED_Line(x0, y0, x1, y1, color);
    OLED_Line(x1, y1, x2, y2, color);
    OLED_Line(x2, y2, x0, y0, color);
}

// Punto medio. Con INVERSE algunos puntos se repiten y se anulan.
void OLED_Circle(int16_t x0, int16_t y0, int16_t r, uint8_t color) {
    int16_t x = r, y = 0, err = 1 - r;
    while (x >= y) {
        OLED_DrawPixel(x0 + x, y0 + y, color); OLED_DrawPixel(x0 - x, y0 + y, color);
        OLED_DrawPixel(x0 + x, y0 - y, color); OLED_DrawPixel(x0 - x, y0 - y, color);
        OLED_DrawPixel(x0 + y, y0 + x, color); OLED_DrawPixel(x0 - y, y0 + x, color);
        OLED_DrawPixel(x0 + y, y0 - x, color); OLED_DrawPixel(x0 - y, y0 - x, color);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}

void OLED_Image(const uint8_t *image) {
    uint8_t i;
    // XC8 pierde el byte alto de "puntero + indice de 16 bits" y calcula
    // "tile_page * OLED_WIDTH" en 8 bits: se avanza de 64 en 64 (con 128 XC8 resta).
    for (i = (uint8_t)(tile_page << 1); i; i--) image += TILE;  // 2 trozos = 1 pagina
    image += tile_x;
    for (i = 0; i < TILE; i++) buf[i] = image[i];
}

// ---- Texto ----
void OLED_SetFont(const uint8_t *f) {
    font = f;
    font_w = f[0];
    font_h = f[1];
    font_first = f[2];
    font_count = f[3];
    font_inverted = 0;
}

void OLED_InvertFont(uint8_t invert) { font_inverted = invert != 0; }

void OLED_Write(int16_t x, int16_t y, char value) {
    uint8_t c = (uint8_t)value - font_first;
    uint8_t cx, cy, bits = 0, mask = 0, on;
    int16_t top = tile_page * 8;
    uint8_t bytes;
    const uint8_t *glyph;

    if (c >= font_count) return;
    // Salta el caracter si no toca el trozo actual
    if (y > top + 7 || y + font_h <= top ||
        x >= tile_x + TILE || x + font_w <= tile_x) return;

    // Mismo fallo de XC8 con font[idx]: se avanza caracter a caracter
    bytes = (uint8_t)((font_w * font_h) >> 3);
    glyph = font + 4;
    while (c--) glyph += bytes;

    if ((font_h & 7) == 0) {        // columnas de 8 bits, LSB arriba
        for (cy = 0; cy < font_h; cy++) {
            for (cx = 0; cx < font_w; cx++) {
                on = (glyph[(uint8_t)((cy >> 3) * font_w + cx)] >> (cy & 7)) & 1;
                OLED_DrawPixel(x + cx, y + cy, on ^ font_inverted);
            }
        }
    } else {                        // bits empaquetados por columna, MSB primero
        for (cx = 0; cx < font_w; cx++) {
            for (cy = 0; cy < font_h; cy++) {
                if (!mask) { bits = *glyph++; mask = 0x80; }
                on = (bits & mask) != 0;
                mask >>= 1;
                OLED_DrawPixel(x + cx, y + cy, on ^ font_inverted);
            }
        }
    }
}

void OLED_Write_Text(int16_t x, int16_t y, const char *text) {
    if (x == RIGHT || x == CENTER) {
        int16_t free_px = OLED_WIDTH - (int16_t)(strlen(text) * font_w);
        x = (x == RIGHT) ? free_px : free_px / 2;
    }
    for (; *text; text++, x += font_w) OLED_Write(x, y, *text);
}
