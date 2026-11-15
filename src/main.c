#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

#define LDR_ADC_CHANNEL  ADC_CHANNEL_2   // GPIO3
#define RELAY_GPIO       GPIO_NUM_47
#define BUTTON_GPIO      GPIO_NUM_0      // BOOT

#define THRESHOLD_DARK   1000
#define THRESHOLD_LIGHT  2000
#define HYSTERESIS       (THRESHOLD_LIGHT - THRESHOLD_DARK)
#define NORMAL_MARGIN    200

#define LOOP_PERIOD_MS   50

static const char *TAG = "light-switch";

void app_main(void)
{
    adc_oneshot_unit_handle_t adc;
    adc_oneshot_unit_init_cfg_t adc_cfg = { .unit_id = ADC_UNIT_1 };
    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&adc_cfg, &adc));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, LDR_ADC_CHANNEL, &chan_cfg));

    gpio_config_t relay_cfg = {
        .pin_bit_mask = 1ULL << RELAY_GPIO,
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&relay_cfg);
    gpio_set_level(RELAY_GPIO, 0);

    gpio_config_t button_cfg = {
        .pin_bit_mask = 1ULL << BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&button_cfg);

    int threshold_dark = THRESHOLD_DARK;
    int threshold_light = THRESHOLD_LIGHT;
    bool relay_on = false;
    bool button_was_pressed = false;

    while (1) {
        int value;
        ESP_ERROR_CHECK(adc_oneshot_read(adc, LDR_ADC_CHANNEL, &value));

        // BOOT: поточний рівень світла стає нормальним
        bool button_pressed = gpio_get_level(BUTTON_GPIO) == 0;
        if (button_pressed && !button_was_pressed) {
            if (value > NORMAL_MARGIN + HYSTERESIS) {
                threshold_light = value - NORMAL_MARGIN;
                threshold_dark = threshold_light - HYSTERESIS;
                ESP_LOGI(TAG, "normal=%d dark=%d light=%d", value, threshold_dark, threshold_light);
            } else {
                ESP_LOGW(TAG, "too dark to calibrate (adc=%d)", value);
            }
        }
        button_was_pressed = button_pressed;

        bool relay_was_on = relay_on;
        if (value < threshold_dark) {
            relay_on = true;
        } else if (value > threshold_light) {
            relay_on = false;
        }

        if (relay_on != relay_was_on) {
            gpio_set_level(RELAY_GPIO, relay_on);
            ESP_LOGI(TAG, "adc=%d relay %s", value, relay_on ? "ON" : "OFF");
        }

        vTaskDelay(pdMS_TO_TICKS(LOOP_PERIOD_MS));
    }
}
