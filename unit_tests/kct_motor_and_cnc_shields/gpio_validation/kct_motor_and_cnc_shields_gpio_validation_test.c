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

typedef struct
{
    unsigned output_calls;
    esp_err_t output_result;
    unsigned level_calls;
    unsigned level_mask;
    unsigned fail_call;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(pin == 4 && mode == GPIO_MODE_OUTPUT, __FILE__, __LINE__);
    ++mock->output_calls;
    return mock->output_result;
}

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(pin == (gpio_num_t)(10u + mock->level_calls), __FILE__, __LINE__);
    mock->level_mask |= level << mock->level_calls;
    ++mock->level_calls;

    return mock->level_calls == mock->fail_call ? ESP_FAIL : ESP_OK;
}

static void test_microsteps(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    const unsigned expected[][6] = {{0u, 1u, 2u, 3u, 4u, 5u}, {0u, 1u, 2u, 3u, 7u, 0u}};
    const kct_motor_driver_model models[] = {KCT_MOTOR_DRIVER_DRV8825, KCT_MOTOR_DRIVER_A4988};
    for(unsigned model = 0u; model < 2u; model++)
    {
        for(unsigned resolution = 0u; resolution < 6u; resolution++)
        {
            mock->level_calls = mock->level_mask = 0u;
            const bool supported = model == 0u || resolution < 5u;
            esp_err_t result = kct_motor_gpio_set_microstep(models[model], resolution, 10, 11, 12);
            kct_unit_test_check(result == (supported ? ESP_OK : ESP_ERR_NOT_SUPPORTED), __FILE__, __LINE__);
            kct_unit_test_check(
                mock->level_calls == (supported ? 3u : 0u) && mock->level_mask == expected[model][resolution], __FILE__,
                __LINE__);
        }
    }

    mock->level_calls = mock->level_mask = 0u;
    kct_unit_test_check(kct_motor_gpio_set_microstep(KCT_MOTOR_DRIVER_DRV8825, 6u, 10, 11, 12) == ESP_ERR_INVALID_ARG &&
            mock->level_calls == 0u,
        __FILE__, __LINE__);
    mock->fail_call = 2u;
    kct_unit_test_check(kct_motor_gpio_set_microstep(KCT_MOTOR_DRIVER_DRV8825, 3u, 10, 11, 12) == ESP_FAIL &&
            mock->level_calls == 2u,
        __FILE__, __LINE__);
}

int main(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(kct_motor_gpio_is_valid_or_unassigned(GPIO_NUM_NC), __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_is_valid_or_unassigned(0), __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_is_valid_or_unassigned(GPIO_NUM_MAX - 1), __FILE__, __LINE__);
    kct_unit_test_check(!kct_motor_gpio_is_valid_or_unassigned(-2), __FILE__, __LINE__);
    kct_unit_test_check(!kct_motor_gpio_is_valid_or_unassigned(GPIO_NUM_MAX), __FILE__, __LINE__);
    gpio_num_t pins[2] = {0};
    size_t count = 0u;
    kct_unit_test_check(kct_motor_gpio_add_unique(GPIO_NUM_NC, pins, &count, 2u) == ESP_ERR_INVALID_ARG, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(GPIO_NUM_MAX, pins, &count, 2u) == ESP_ERR_INVALID_ARG, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(4, pins, NULL, 2u) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    kct_unit_test_check(count == 0u, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(4, pins, &count, 2u) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(count == 1u && pins[0] == 4, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(4, pins, &count, 2u) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    kct_unit_test_check(count == 1u, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(5, pins, &count, 2u) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_add_unique(6, pins, &count, 2u) == ESP_ERR_INVALID_SIZE, __FILE__, __LINE__);
    kct_unit_test_check(count == 2u && pins[1] == 5, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_gpio_configure_output(GPIO_NUM_NC) == ESP_OK && mock->output_calls == 0u, __FILE__,
        __LINE__);
    kct_unit_test_check(kct_motor_gpio_configure_output(4) == ESP_OK && mock->output_calls == 1u, __FILE__, __LINE__);
    mock->output_result = ESP_FAIL;
    kct_unit_test_check(kct_motor_gpio_configure_output(4) == ESP_FAIL && mock->output_calls == 2u, __FILE__, __LINE__);
    test_microsteps();

    return EXIT_SUCCESS;
}

// End of file.
