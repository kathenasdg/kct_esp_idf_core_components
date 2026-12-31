///
/// @file kct_motor_and_cnc_shields_driver_test.c
/// @brief Exercise motor setup, PWM limits and UART write failures without hardware.
/// License: GPL-3.0-or-later
///

#include "kct_motor_driver.h"
#include "esp_rom_sys.h"
#include "kct_unit_test_check.h"

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    return pin >= 0 && mode == GPIO_MODE_OUTPUT ? ESP_OK : ESP_FAIL;
}

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    return pin >= 0 && level <= 1u ? ESP_OK : ESP_FAIL;
}

esp_err_t gpio_reset_pin(gpio_num_t pin)
{
    return pin >= 0 ? ESP_OK : ESP_FAIL;
}

void esp_rom_delay_us(uint32_t microseconds)
{
    kct_unit_test_check(microseconds == 10u, __FILE__, __LINE__);
}

esp_err_t ledc_timer_config(const ledc_timer_config_t *timer)
{
    return timer->freq_hz == 20000u && timer->duty_resolution == 10u ? ESP_OK : ESP_FAIL;
}

esp_err_t ledc_channel_config(const ledc_channel_config_t *channel)
{
    return channel->gpio_num >= 0 && channel->duty == 0u ? ESP_OK : ESP_FAIL;
}

esp_err_t ledc_stop(ledc_mode_t mode, ledc_channel_t channel, uint32_t idle)
{
    return idle == 0u && ledc_update_duty(mode, channel) == ESP_OK ? ESP_OK : ESP_FAIL;
}

esp_err_t ledc_set_duty(ledc_mode_t mode, ledc_channel_t channel, uint32_t duty)
{
    const uint32_t expected = channel == LEDC_CHANNEL_0 ? 1023u : 511u;
    return mode == LEDC_LOW_SPEED_MODE && (duty == 0u || duty == expected) ? ESP_OK : ESP_FAIL;
}

esp_err_t ledc_update_duty(ledc_mode_t mode, ledc_channel_t channel)
{
    return mode == LEDC_LOW_SPEED_MODE && channel <= LEDC_CHANNEL_1 ? ESP_OK : ESP_FAIL;
}

int uart_write_bytes(uart_port_t port, const uint8_t *data, size_t size)
{
    const uint8_t prefix[] = {0x05, 0x00, 0x92, 0x12, 0x34, 0x56, 0x78};
    kct_unit_test_check(size == 8u && memcmp(data, prefix, sizeof(prefix)) == 0, __FILE__, __LINE__);
    return port == 0 ? 8 : 7;
}

int main(void)
{
    kct_motor_driver driver = {0};
    kct_motor_driver_configuration config = {0};
    kct_unit_test_check(kct_motor_driver_get_default_configuration(KCT_MOTOR_DRIVER_DRV8825, &config) ==
        ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_initialize(&driver, &config) != ESP_OK, __FILE__, __LINE__);
    config.step_gpio_number = 4;
    config.direction_gpio_number = 5;
    config.enable_gpio_number = 6;
    kct_unit_test_check(kct_motor_driver_initialize(&driver, &config) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_set_enabled(&driver, true) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_set_direction(&driver, true) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_step(&driver, 10u) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_deinitialize(&driver) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_step(&driver, 10u) != ESP_OK, __FILE__, __LINE__);

    kct_unit_test_check(kct_motor_driver_get_default_configuration(KCT_MOTOR_DRIVER_TB6612FNG, &config) ==
        ESP_OK, __FILE__, __LINE__);
    config.standby_gpio_number = 4;
    config.motor_one_input_one_gpio_number = 5;
    config.motor_one_input_two_gpio_number = 6;
    config.motor_two_input_one_gpio_number = 7;
    config.motor_two_input_two_gpio_number = 8;
    config.pwm_channel_one_configuration.gpio_num = 9;
    config.pwm_channel_two_configuration.gpio_num = 10;
    kct_unit_test_check(kct_motor_driver_initialize(&driver, &config) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_set_tb6612_motor_speed(&driver, 1, 1000) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_set_tb6612_motor_speed(&driver, 2, -500) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_set_tb6612_motor_speed(&driver, 1, 1001) == ESP_ERR_INVALID_ARG,
        __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_deinitialize(&driver) == ESP_OK, __FILE__, __LINE__);

    kct_unit_test_check(kct_motor_driver_tmc2208_write_register(0, 0x12, 0x12345678) == ESP_OK, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_tmc2208_write_register(1, 0x12, 0x12345678) == ESP_FAIL, __FILE__, __LINE__);
    kct_unit_test_check(kct_motor_driver_tmc2208_write_register(0, 0x80, 0) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
    return EXIT_SUCCESS;
}

// End of file.
