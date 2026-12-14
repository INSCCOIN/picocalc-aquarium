/*
 * platform_starter.c - the display, keyboard and font parts of platform.h,
 * written against the picocalc-text-starter drivers by Blair Leduc. The same
 * file is used by the firmware and by the desktop build, where the SDL2 shim
 * re-implements those drivers.
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>

#include "lcd.h"            /* lcd_init(), lcd_blit(), lcd_clear_screen()  */
#include "southbridge.h"    /* sb_init(), sb_read_keyboard()               */
#include "keyboard.h"       /* KEY_* codes, KEY_STATE_* values             */
#include "font.h"           /* font_8x10, GLYPH_HEIGHT                     */

#include "platform.h"

void plat_io_init(void)
{
    sb_init();                  /* keyboard / south-bridge I2C (no bg poll) */
    lcd_init();                 /* ST7365P LCD */
    lcd_enable_cursor(false);   /* no blinking text cursor */
    lcd_clear_screen();
}

void plat_blit(const uint16_t *pixels, int x, int y, int w, int h)
{
    lcd_blit(pixels, (uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h);
}

int plat_key_poll(int *code, int *down)
{
    for (;;) {
        uint16_t e = sb_read_keyboard();
        if (e == 0)
            return 0;

        uint8_t st = (uint8_t)(e >> 8);
        uint8_t k  = (uint8_t)(e & 0xFF);
        if (st == KEY_STATE_IDLE)
            continue;
        if (k == KEY_MOD_SHL || k == KEY_MOD_SHR || k == KEY_MOD_CTRL ||
            k == KEY_MOD_ALT || k == KEY_MOD_SYM)
            continue;

        switch (k) {
        case KEY_LEFT:  *code = PK_LEFT;  break;
        case KEY_RIGHT: *code = PK_RIGHT; break;
        case KEY_UP:    *code = PK_UP;    break;
        case KEY_DOWN:  *code = PK_DOWN;  break;
        case KEY_ENTER: *code = PK_ENTER; break;
        case KEY_ESC:   *code = PK_ESC;   break;
        case KEY_TAB:   *code = PK_TAB;   break;
        case KEY_BACKSPACE: *code = PK_BKSP; break;
        case KEY_DEL:   *code = PK_DEL;   break;
        case KEY_F1:    *code = PK_F1;    break;
        case KEY_F2:    *code = PK_F2;    break;
        case KEY_F3:    *code = PK_F3;    break;
        case KEY_F4:    *code = PK_F4;    break;
        case KEY_F5:    *code = PK_F5;    break;
        default:
            if (k >= 0x80)              /* some other special key: unused */
                continue;
            *code = k;                  /* a plain character              */
            break;
        }
        *down = (st != KEY_STATE_RELEASED);
        return 1;
    }
}

const uint8_t *plat_glyph(unsigned char ch)
{
    return &font_8x10.glyphs[(unsigned)ch * GLYPH_HEIGHT];
}
