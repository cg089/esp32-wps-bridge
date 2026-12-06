#include "ui.h"

#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "sdkconfig.h"

#define TICK_MS           50
#define DEBOUNCE_TICKS    2
#define LONG_PRESS_TICKS  (3000 / TICK_MS)

static volatile ui_led_t s_led = UI_LED_OFF;
static ui_press_cb_t s_on_press;

static bool led_level(ui_led_t state, unsigned tick, bool long_held)
{
    unsigned ms = tick * TICK_MS;

    if (long_held) return (ms % 100) < 50;      /* schnelles Flackern: loslassen */

    switch (state) {
    case UI_LED_READY:
        return (ms % 1000) < 500;
    case UI_LED_SUCCESS:
        return true;
    case UI_LED_SETUP: {
        unsigned phase = ms % 1200;
        return phase < 150 || (phase >= 300 && phase < 450);
    }
    case UI_LED_OFF:
    default:
        return false;
    }
}

static void tick_cb(void *arg)
{
    static unsigned tick;
    static unsigned held;
    static bool armed;      /* erst nach dem ersten Loslassen auswerten */

    bool pressed = gpio_get_level(CONFIG_WPSB_BUTTON_GPIO) == 0;
    tick++;

    if (pressed) {
        if (armed && held < LONG_PRESS_TICKS) held++;
    } else {
        unsigned duration = held;
        held = 0;
        armed = true;
        if (duration >= LONG_PRESS_TICKS) {
            s_on_press(UI_PRESS_LONG);
        } else if (duration >= DEBOUNCE_TICKS) {
            s_on_press(UI_PRESS_SHORT);
        }
    }
    gpio_set_level(CONFIG_WPSB_LED_GPIO, led_level(s_led, tick, held >= LONG_PRESS_TICKS));
}

void ui_init(ui_press_cb_t on_press)
{
    s_on_press = on_press;

    const gpio_config_t button = {
        .pin_bit_mask = 1ULL << CONFIG_WPSB_BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    const gpio_config_t led = {
        .pin_bit_mask = 1ULL << CONFIG_WPSB_LED_GPIO,
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&button));
    ESP_ERROR_CHECK(gpio_config(&led));

    static esp_timer_handle_t timer;
    const esp_timer_create_args_t args = { .callback = tick_cb, .name = "ui" };
    ESP_ERROR_CHECK(esp_timer_create(&args, &timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(timer, TICK_MS * 1000));
}

void ui_set_led(ui_led_t state)
{
    s_led = state;
}
