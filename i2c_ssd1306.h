// SSD1306 128x64 por I2C para PIC16F887 (SCL = RC3, SDA = RC4).
// API basada en la libreria SSD1306 de xpress_embedo, modificada por
// Pedro Sanchez Ramirez (@MrChunckuee). Aqui no hay framebuffer de 1024 bytes:
// la escena se redibuja en 16 trozos de 64 bytes.
//
//   do {
//       OLED_Line(0, 0, 127, 63, WHITE);   // solo dibujo, igual en cada vuelta
//   } while (OLED_Update());               // envia el trozo; 0 al terminar
#ifndef I2C_SSD1306_H
#define I2C_SSD1306_H

#include <stdint.h>

#define SSD1306_ADDR    0x78    // 0x3C << 1; la otra opcion es 0x7A
#define OLED_WIDTH      128
#define OLED_HEIGHT     64

#define BLACK   0
#define WHITE   1
#define INVERSE 2

// Valores especiales de x para OLED_Write_Text
#define LEFT    0
#define RIGHT   254
#define CENTER  255

extern const uint8_t SMALL_FONTS[];     // 6x8
extern const uint8_t TINY_FONTS[];      // 4x6

uint8_t OLED_Init(void);                // 0 si la pantalla no responde
uint8_t OLED_Update(void);
uint8_t OLED_Width(void);
uint8_t OLED_Height(void);
void OLED_SetContrast(uint8_t contrast);
void OLED_InvertDisplay(uint8_t value);

// Dibujo: usar dentro del ciclo do { } while (OLED_Update());
void OLED_ClearDisplay(void);
void OLED_FillDisplay(void);
void OLED_DrawPixel(int16_t x, int16_t y, uint8_t color);
void OLED_H_Line(int16_t x_start, int16_t x_end, int16_t y, uint8_t color);
void OLED_V_Line(int16_t y_start, int16_t y_end, int16_t x, uint8_t color);
void OLED_Line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color);
void OLED_Rectangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t color);
void OLED_FillRectangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t color);
void OLED_Triangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t color);
void OLED_Circle(int16_t x0, int16_t y0, int16_t r, uint8_t color);
void OLED_Image(const uint8_t *image);  // 1024 bytes por paginas

void OLED_SetFont(const uint8_t *font);
void OLED_InvertFont(uint8_t invert);
void OLED_Write(int16_t x, int16_t y, char value);
void OLED_Write_Text(int16_t x, int16_t y, const char *text);

#endif /* I2C_SSD1306_H */
