// SPDX-License-Identifier: MIT
/*
 * pdc_efi64dos.c
 *
 * PDCursesMod ANSI/VT100 backend for EFI64-DOS.
 * Turns any curses app into standard ANSI escape sequences over stdout.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <curspriv.h>
#include "efi64dos.h"

#define USE_UNICODE_ACS_CHARS 0
#include <common/acs_defs.h>

enum PDC_port PDC_port_val = PDC_PORT_VT;

/* Map PDCurses default BGR colors to ANSI SGR offsets. */
static const int ansi_color_map[8] = {
    0, /* COLOR_BLACK   (0) -> 30/40 */
    4, /* COLOR_BLUE    (1) -> 34/44 */
    2, /* COLOR_GREEN   (2) -> 32/42 */
    6, /* COLOR_CYAN    (3) -> 36/46 */
    1, /* COLOR_RED     (4) -> 31/41 */
    5, /* COLOR_MAGENTA (5) -> 35/45 */
    3, /* COLOR_YELLOW  (6) -> 33/43 */
    7  /* COLOR_WHITE   (7) -> 37/47 */
};

static int cached_key = -1;

int PDC_get_rows(void) {
    uint32_t h = fb_height();
    return h ? (int)(h / 16) : 25; /* Assumes 8x16 console font */
}

int PDC_get_columns(void) {
    uint32_t w = fb_width();
    return w ? (int)(w / 8) : 80;
}

int PDC_scr_open(void) {
    SP->orig_attr = FALSE;
    SP->mono = FALSE;
    SP->termattrs = A_BOLD | A_REVERSE | A_COLOR;
    COLORS = 16;
    SP->audible = FALSE;
    SP->lines = PDC_get_rows();
    SP->cols = PDC_get_columns();
    SP->mouse_wait = PDC_CLICK_PERIOD;
    SP->visibility = 1;

    /* Clear screen and home cursor */
    printf("\x1b[0m\x1b[2J\x1b[H\x1b[?25h");
    fflush(stdout);
    return OK;
}

int PDC_get_cursor_mode(void) {
    return SP->visibility;
}

void PDC_doupdate(void) {
    fflush(stdout);
}

bool PDC_has_mouse(void) {
    return FALSE;
}

int PDC_set_blink(bool enabled) {
    return enabled ? ERR : OK;
}

int PDC_set_bold(bool enabled) {
    if (enabled) SP->termattrs |= A_BOLD;
    else SP->termattrs &= ~A_BOLD;
    return OK;
}

/* The terminal has a fixed palette. PDCurses supplies its RGB values. */
bool PDC_can_change_color(void) {
    return FALSE;
}

int PDC_init_color(int color, int red, int green, int blue) {
    return ERR;
}

int PDC_color_content(int color, int *red, int *green, int *blue) {
    return ERR;
}

void PDC_scr_close(void) {
    /* Reset attributes, show cursor, move to bottom */
    printf("\x1b[0m\x1b[?25h\x1b[%d;1H\n", PDC_get_rows());
    fflush(stdout);
}

void PDC_scr_free(void) {
}

void PDC_reset_prog_mode(void) {
    printf("\x1b[?25%c", SP->visibility ? 'h' : 'l');
    fflush(stdout);
}

void PDC_reset_shell_mode(void) {
    printf("\x1b[0m\x1b[?25h");
    fflush(stdout);
}

int PDC_resize_screen(int nlines, int ncols) {
    (void)nlines;
    (void)ncols;
    return ERR;
}

void PDC_restore_screen_mode(int i) {
    (void)i;
}

void PDC_save_screen_mode(int i) {
    (void)i;
}

int PDC_curs_set(int visibility) {
    int old = SP->visibility;
    SP->visibility = visibility;
    printf("\x1b[?25%c", visibility ? 'h' : 'l');
    fflush(stdout);
    return old;
}

void PDC_gotoyx(int row, int col) {
    /* ANSI cursor coordinates are 1-based */
    printf("\x1b[%d;%dH", row + 1, col + 1);
    fflush(stdout);
}

void PDC_transform_line(int lineno, int x, int len, const chtype *srcp) {
    /* Position cursor at start of dirty span (1-based) */
    printf("\x1b[%d;%dH", lineno + 1, x + 1);

    int last_fg = -1;
    int last_bg = -1;
    attr_t last_attr = (attr_t)-1;

    for (int i = 0; i < len; i++) {
        chtype ch = srcp[i];
        attr_t attr = ch & A_ATTRIBUTES;
        short fg = 7, bg = 0;
        pair_content(PAIR_NUMBER(attr), &fg, &bg);

        if (fg < 0) fg = COLOR_WHITE;
        if (bg < 0) bg = COLOR_BLACK;
        if (attr & A_REVERSE) {
            short tmp = fg;
            fg = bg;
            bg = tmp;
        }

        if (fg != last_fg || bg != last_bg || (attr & A_BOLD) != (last_attr & A_BOLD)) {
            int bold = ((attr & A_BOLD) || (fg & 8)) ? 1 : 0;
            int fg_sgr = 30 + ansi_color_map[fg & 7];
            int bg_sgr = ((bg & 8) ? 100 : 40) + ansi_color_map[bg & 7];
            printf("\x1b[0;%d;%d;%dm", bold, fg_sgr, bg_sgr);
            last_fg = fg;
            last_bg = bg;
            last_attr = attr;
        }

        unsigned char c = (unsigned char)(ch & A_CHARTEXT);
        if (attr & A_ALTCHARSET) c = (unsigned char)acs_map[c & 0x7f];
        if (c < 0x20 || c == 0x7F) {
            c = ' ';
        }
        putchar(c);
    }

    fflush(stdout);
}

bool PDC_check_key(void) {
    if (cached_key != -1) {
        return TRUE;
    }
    int ch = getchar();
    if (ch == EOF) {
        clearerr(stdin);
        return FALSE;
    }
    cached_key = ch;
    return TRUE;
}

int PDC_get_key(void) {
    int ch;
    if (cached_key != -1) {
        ch = cached_key;
        cached_key = -1;
    } else {
        ch = getchar();
        if (ch == EOF) {
            clearerr(stdin);
            return -1;
        }
    }

    /* Decode ANSI escape sequences (Arrow keys, Home, End, Delete) */
    if (ch == 0x1B) {
        int c1 = getchar();
        if (c1 == EOF) {
            clearerr(stdin);
            return 0x1B; /* Standalone ESC */
        }
        if (c1 == '[') {
            int c2 = getchar();
            if (c2 == EOF) {
                clearerr(stdin);
                return 0x1B;
            }
            switch (c2) {
                case 'A': return KEY_UP;
                case 'B': return KEY_DOWN;
                case 'C': return KEY_RIGHT;
                case 'D': return KEY_LEFT;
                case 'H': return KEY_HOME;
                case 'F': return KEY_END;
                case '3': {
                    int c3 = getchar(); /* Consume trailing '~' */
                    if (c3 == EOF) clearerr(stdin);
                    return KEY_DC;
                }
            }
        }
        return 0x1B;
    }

    if (ch == '\r') return '\n';
    if (ch == 127 || ch == 8) return KEY_BACKSPACE;
    return ch;
}

void PDC_flushinp(void) {
    cached_key = -1;
    while (getchar() != EOF) {
    }
    clearerr(stdin);
}

void PDC_set_keyboard_binary(bool on) {
    edos_tty_raw(on);
}

void PDC_napms(int ms) {
    if (ms > 0) {
        usleep((useconds_t)ms * 1000);
    }
}

void PDC_beep(void) {
    putchar('\a');
    fflush(stdout);
}

const char *PDC_sysname(void) {
    return "EFI64-DOS";
}

int PDC_modifiers_set(void) {
    return OK;
}

int PDC_mouse_set(void) {
    return ERR;
}

void PDC_set_title(const char *title) {
    (void)title;
}
