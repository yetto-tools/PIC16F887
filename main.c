// Demo del OLED SSD1306 128x64 por I2C. El dispositivo y el reloj estan en pyxpic.toml.
// PIC: PIC16F887
#include <xc.h>

#pragma config FOSC  = INTRC_NOCLKOUT
#pragma config WDTE  = OFF
#pragma config PWRTE = ON
#pragma config MCLRE = ON
#pragma config CP    = OFF
#pragma config CPD   = OFF
#pragma config BOREN = ON
#pragma config IESO  = OFF
#pragma config FCMEN = OFF
#pragma config LVP   = OFF
#pragma config BOR4V = BOR40V
#pragma config WRT   = OFF

#include "i2c_ssd1306.h"
#include "sprites.h"

#define _XTAL_FREQ 8000000

// El LED cambia n veces: lento = entre pantallas, rapido = error
static void blink(uint8_t n, uint8_t rapido) {
    while (n--) {
        PORTBbits.RB0 = !PORTBbits.RB0;
        if (rapido) __delay_ms(100);
        else        __delay_ms(2000);
    }
}

void main(void) {
    uint8_t i;

    OSCCON = 0x71;              // oscilador interno a 8 MHz
    ANSEL = 0;
    ANSELH = 0;
    TRISBbits.TRISB0 = 0;       // LED de actividad

    while (!OLED_Init()) blink(10, 1);  // LED rapido: la pantalla no responde

    while (1) {
        // Titulo en la franja amarilla (filas 0-15), figuras en la azul
        do {
            OLED_SetFont(SMALL_FONTS);
            OLED_Write_Text(CENTER, 4, "PIC16F887");
            OLED_Rectangle(0, 16, 127, 63, WHITE);
            OLED_Circle(24, 40, 16, WHITE);
            OLED_Triangle(64, 22, 48, 56, 80, 56, WHITE);
            OLED_FillRectangle(92, 26, 116, 54, WHITE);
            OLED_Line(92, 26, 116, 54, BLACK);
        } while (OLED_Update());
        blink(1, 0);

        do {
            OLED_SetFont(SMALL_FONTS);
            OLED_Write_Text(CENTER, 4, "abcdefg 0123456789");
            OLED_InvertFont(1);
            OLED_Write_Text(CENTER, 24, " Invertido ");
            OLED_SetFont(TINY_FONTS);
            OLED_Write_Text(LEFT, 48, "fuente pequena 4x6");
            OLED_Write_Text(RIGHT, 56, "fin");
        } while (OLED_Update());
        blink(1, 0);

        do {
            for (i = 0; i < 128; i += 16) OLED_Line(0, 0, i, 63, WHITE);
            for (i = 0; i < 64; i += 16) OLED_Line(0, 0, 127, i, WHITE);
        } while (OLED_Update());
        blink(1, 0);

        do { OLED_Image(bank); } while (OLED_Update());
        blink(1, 0);

        do { OLED_Image(house); } while (OLED_Update());
        blink(1, 0);
    }
}
