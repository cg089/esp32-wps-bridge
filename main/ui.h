/* Status-LED und Taste. */
#pragma once

typedef enum {
    UI_LED_OFF,
    UI_LED_READY,       /* langsames Blinken: koppelbereit */
    UI_LED_SUCCESS,     /* dauerhaft an: gekoppelt */
    UI_LED_SETUP,       /* Doppelblinken: Setup-WLAN */
} ui_led_t;

typedef enum {
    UI_PRESS_SHORT,
    UI_PRESS_LONG,      /* mindestens 3 s */
} ui_press_t;

typedef void (*ui_press_cb_t)(ui_press_t press);

/* Der Callback kommt beim Loslassen der Taste. */
void ui_init(ui_press_cb_t on_press);
void ui_set_led(ui_led_t state);
