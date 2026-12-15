///
/// @file kct_touch_controllers_reset_sequence_test.c
///
/// @brief Check reset order, controller delays and GPIO errors.
///
/// Developer: Philip Wyett <development.group@kathenas.org>, All rights reserved.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "kct_touch_controllers.h"
#include "freertos/task.h"

static unsigned step;
static unsigned fail_at;
static TickType_t ready_delay;

esp_err_t gpio_config(const gpio_config_t *configuration)
{
    kct_unit_test_check(++step == 1u, __FILE__, __LINE__);
    kct_unit_test_check(configuration->pin_bit_mask == (UINT64_C(1) << 4), __FILE__, __LINE__);
    kct_unit_test_check(configuration->mode == GPIO_MODE_OUTPUT, __FILE__, __LINE__);
    kct_unit_test_check(configuration->pull_up_en == GPIO_PULLUP_DISABLE, __FILE__, __LINE__);
    kct_unit_test_check(configuration->pull_down_en == GPIO_PULLDOWN_DISABLE, __FILE__, __LINE__);
    kct_unit_test_check(configuration->intr_type == GPIO_INTR_DISABLE, __FILE__, __LINE__);
    return fail_at == step ? ESP_FAIL : ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    ++step;
    kct_unit_test_check(pin == 4, __FILE__, __LINE__);
    kct_unit_test_check((step == 2u && level == 0u) || (step == 4u && level == 1u), __FILE__, __LINE__);
    return fail_at == step ? ESP_FAIL : ESP_OK;
}

void vTaskDelay(TickType_t ticks)
{
    ++step;
    kct_unit_test_check((step == 3u && ticks == pdMS_TO_TICKS(10u)) ||
        (step == 5u && ticks == ready_delay), __FILE__, __LINE__);
}

static void check_controller(esp_err_t (*prepare)(gpio_num_t), uint32_t milliseconds)
{
    ready_delay = pdMS_TO_TICKS(milliseconds);
    step = 0u;
    fail_at = 0u;
    kct_unit_test_check(prepare(GPIO_NUM_NC) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    kct_unit_test_check(prepare(GPIO_NUM_MAX) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    kct_unit_test_check(step == 0u, __FILE__, __LINE__);
    kct_unit_test_check(prepare(4) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(step == 5u, __FILE__, __LINE__);

    const unsigned failures[] = {1u, 2u, 4u};
    for(size_t i = 0; i < sizeof(failures) / sizeof(failures[0]); ++i)
    {
        step = 0u;
        fail_at = failures[i];
        kct_unit_test_check(prepare(4) == ESP_FAIL, __FILE__, __LINE__);
        kct_unit_test_check(step == fail_at, __FILE__, __LINE__);
    }
}

int main(void)
{
    check_controller(kct_touch_controllers_cst816s_prepare, 50u);
    check_controller(kct_touch_controllers_cst9220_prepare, 100u);
    check_controller(kct_touch_controllers_ft6336u_prepare, 500u);
    return EXIT_SUCCESS;
}

// End of file.
