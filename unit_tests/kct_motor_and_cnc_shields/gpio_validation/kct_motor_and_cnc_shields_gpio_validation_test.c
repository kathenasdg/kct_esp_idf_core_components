///
/// @file kct_motor_and_cnc_shields_gpio_validation_test.c
///
/// @brief Check motor pin validation and optional output setup.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_motor_gpio.h"

#define CHECK(condition) kct_unit_test_check((condition), __FILE__, __LINE__)

static unsigned output_calls;
static esp_err_t output_result;

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    CHECK(pin == 4 && mode == GPIO_MODE_OUTPUT);
    ++output_calls;
    return output_result;
}

int main(void)
{
    CHECK(kct_motor_gpio_is_valid_or_unassigned(GPIO_NUM_NC));
    CHECK(kct_motor_gpio_is_valid_or_unassigned(0));
    CHECK(kct_motor_gpio_is_valid_or_unassigned(GPIO_NUM_MAX - 1));
    CHECK(!kct_motor_gpio_is_valid_or_unassigned(-2));
    CHECK(!kct_motor_gpio_is_valid_or_unassigned(GPIO_NUM_MAX));
    gpio_num_t pins[2] = {0};
    size_t count = 0u;
    CHECK(kct_motor_gpio_add_unique(GPIO_NUM_NC, pins, &count, 2u) == ESP_ERR_INVALID_ARG);
    CHECK(kct_motor_gpio_add_unique(GPIO_NUM_MAX, pins, &count, 2u) == ESP_ERR_INVALID_ARG);
    CHECK(kct_motor_gpio_add_unique(4, pins, NULL, 2u) == ESP_ERR_INVALID_ARG);
    CHECK(count == 0u);
    CHECK(kct_motor_gpio_add_unique(4, pins, &count, 2u) == ESP_OK);
    CHECK(count == 1u && pins[0] == 4);
    CHECK(kct_motor_gpio_add_unique(4, pins, &count, 2u) == ESP_ERR_INVALID_ARG);
    CHECK(count == 1u);
    CHECK(kct_motor_gpio_add_unique(5, pins, &count, 2u) == ESP_OK);
    CHECK(kct_motor_gpio_add_unique(6, pins, &count, 2u) == ESP_ERR_INVALID_SIZE);
    CHECK(count == 2u && pins[1] == 5);
    CHECK(kct_motor_gpio_configure_output(GPIO_NUM_NC) == ESP_OK && output_calls == 0u);
    CHECK(kct_motor_gpio_configure_output(4) == ESP_OK && output_calls == 1u);
    output_result = ESP_FAIL;
    CHECK(kct_motor_gpio_configure_output(4) == ESP_FAIL && output_calls == 2u);
    return EXIT_SUCCESS;
}

// End of file.
