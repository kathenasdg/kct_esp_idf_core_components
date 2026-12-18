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

static unsigned output_calls;
static esp_err_t output_result;

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    kct_unit_test_check(pin == 4 && mode == GPIO_MODE_OUTPUT, __FILE__, __LINE__);
    ++output_calls;
    return output_result;
}

static unsigned level_calls;
static unsigned level_mask;
static unsigned fail_call;

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    kct_unit_test_check(pin == (gpio_num_t)(10u + level_calls), __FILE__, __LINE__);
    level_mask |= level << level_calls;
    ++level_calls;

    return level_calls == fail_call ? ESP_FAIL : ESP_OK;
}

static void test_microsteps(void)
{
    const unsigned expected[][6] = {{0u, 1u, 2u, 3u, 4u, 5u}, {0u, 1u, 2u, 3u, 7u, 0u}};
    const kct_motor_driver_model models[] = {KCT_MOTOR_DRIVER_DRV8825, KCT_MOTOR_DRIVER_A4988};
    for(unsigned model = 0u; model < 2u; model++)
    {
        for(unsigned resolution = 0u; resolution < 6u; resolution++)
        {
            level_calls = level_mask = 0u;
            const bool supported = model == 0u || resolution < 5u;
            esp_err_t result = kct_motor_gpio_set_microstep(models[model], resolution, 10, 11, 12);
            kct_unit_test_check(result == (supported ? ESP_OK : ESP_ERR_NOT_SUPPORTED),
                __FILE__, __LINE__);
            kct_unit_test_check(level_calls == (supported ? 3u : 0u) &&
                level_mask == expected[model][resolution], __FILE__, __LINE__);
        }
    }

    level_calls = level_mask = 0u;
    kct_unit_test_check(kct_motor_gpio_set_microstep(KCT_MOTOR_DRIVER_DRV8825, 6u, 10, 11, 12)
        == ESP_ERR_INVALID_ARG && level_calls == 0u, __FILE__, __LINE__);
    fail_call = 2u;
    kct_unit_test_check(kct_motor_gpio_set_microstep(KCT_MOTOR_DRIVER_DRV8825, 3u, 10, 11, 12)
        == ESP_FAIL && level_calls == 2u, __FILE__, __LINE__);
}

int main(void)
{
    kct_unit_test_check(kct_motor_gpio_is_valid_or_unassigned(GPIO_NUM_NC), __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_is_valid_or_unassigned(0), __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_is_valid_or_unassigned(GPIO_NUM_MAX - 1), __FILE__, __LINE__);
    kct_unit_test_check(!kct_motor_gpio_is_valid_or_unassigned(-2), __FILE__, __LINE__);
    kct_unit_test_check(!kct_motor_gpio_is_valid_or_unassigned(GPIO_NUM_MAX), __FILE__, __LINE__);
    gpio_num_t pins[2] = {0};
    size_t count = 0u;
    kct_unit_test_check(kct_motor_gpio_add_unique(GPIO_NUM_NC, pins, &count, 2u) == ESP_ERR_INVALID_ARG,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(GPIO_NUM_MAX, pins, &count, 2u) == ESP_ERR_INVALID_ARG,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(4, pins, NULL, 2u) == ESP_ERR_INVALID_ARG,
        __FILE__, __LINE__);
    kct_unit_test_check(count == 0u, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(4, pins, &count, 2u) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(count == 1u && pins[0] == 4, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(4, pins, &count, 2u) == ESP_ERR_INVALID_ARG,
        __FILE__, __LINE__);
    kct_unit_test_check(count == 1u, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(5, pins, &count, 2u) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(6, pins, &count, 2u) == ESP_ERR_INVALID_SIZE,
        __FILE__, __LINE__);
    kct_unit_test_check(count == 2u && pins[1] == 5, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_configure_output(GPIO_NUM_NC) == ESP_OK && output_calls == 0u,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_configure_output(4) == ESP_OK && output_calls == 1u,
        __FILE__, __LINE__);
    output_result = ESP_FAIL;
    kct_unit_test_check(kct_motor_gpio_configure_output(4) == ESP_FAIL && output_calls == 2u,
        __FILE__, __LINE__);
    test_microsteps();

    return EXIT_SUCCESS;
}

// End of file.
