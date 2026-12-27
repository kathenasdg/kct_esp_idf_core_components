///
/// @file kct_motor_and_cnc_shields_rmt_lifecycle_test.c
///
/// @brief Exercise RMT failures without leaving a borrowed symbol or driver resource unowned.
///
/// License: GPL-3.0-or-later
///

#include "kct_unit_test_check.h"
#include "driver/rmt_tx.h"
#include "esp_heap_caps.h"
#include "esp_rom_sys.h"
#include "kct_cnc_motion.h"

struct mock_rmt_channel
{
    bool allocated, enabled;
    const rmt_symbol_word_t *pending;
};

struct mock_rmt_encoder
{
    bool allocated;
};

struct mock_rmt_sync
{
    bool allocated;
};

typedef struct
{
    struct mock_rmt_channel channels[4];
    struct mock_rmt_encoder encoders[4];
    struct mock_rmt_sync sync;
    bool motors_enabled, fail_wait, fail_disable, fail_delete_channel, fail_delete_encoder, fail_delete_sync,
    fail_encoder;
    size_t allocations, transmitted, completed, sync_created;
} kct_test_fixture;

// SDK callbacks without a context parameter share a fixture only within this test thread.
static kct_test_fixture *kct_get_fixture(void)
{
    static _Thread_local kct_test_fixture fixture;
    return &fixture;
}

void *heap_caps_malloc(size_t size, uint32_t caps)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check((caps & MALLOC_CAP_INTERNAL) != 0u, __FILE__, __LINE__);
    void *p = malloc(size);
    kct_unit_test_check(p != NULL, __FILE__, __LINE__);
    mock->allocations++;
    return p;
}

void heap_caps_free(void *p)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(mock->allocations == 1u, __FILE__, __LINE__);
    for(size_t i = 0u; i < 4u; i++)
    {
        kct_unit_test_check(!mock->channels[i].allocated && mock->channels[i].pending == NULL, __FILE__, __LINE__);
        kct_unit_test_check(!mock->encoders[i].allocated, __FILE__, __LINE__);
    }
    kct_unit_test_check(!mock->sync.allocated, __FILE__, __LINE__);
    mock->allocations--;
    free(p);
}

esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t *config, rmt_channel_handle_t *handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(config->resolution_hz == 1000000u, __FILE__, __LINE__);
    for(size_t i = 0u; i < 4u; i++)
    {
        if(!mock->channels[i].allocated)
        {
            mock->channels[i].allocated = true;
            *handle = &mock->channels[i];
            return ESP_OK;
        }
    }
    return ESP_ERR_NO_MEM;
}

esp_err_t rmt_new_copy_encoder(const rmt_copy_encoder_config_t *config, rmt_encoder_handle_t *handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    (void)config;
    if(mock->fail_encoder)
        return ESP_ERR_NO_MEM;
    for(size_t i = 0u; i < 4u; i++)
    {
        if(!mock->encoders[i].allocated)
        {
            mock->encoders[i].allocated = true;
            *handle = &mock->encoders[i];
            return ESP_OK;
        }
    }
    return ESP_ERR_NO_MEM;
}

esp_err_t rmt_enable(rmt_channel_handle_t handle)
{
    kct_unit_test_check(handle->allocated && !handle->enabled, __FILE__, __LINE__);
    handle->enabled = true;
    return ESP_OK;
}

esp_err_t rmt_disable(rmt_channel_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle->allocated && handle->enabled, __FILE__, __LINE__);
    if(mock->fail_disable)
        return ESP_FAIL;
    handle->enabled = false;
    handle->pending = NULL;
    return ESP_OK;
}

esp_err_t rmt_del_channel(rmt_channel_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(
        handle->allocated && !handle->enabled && handle->pending == NULL && !mock->sync.allocated, __FILE__, __LINE__);
    if(mock->fail_delete_channel)
        return ESP_FAIL;
    handle->allocated = false;
    return ESP_OK;
}

esp_err_t rmt_del_encoder(rmt_encoder_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle->allocated, __FILE__, __LINE__);
    if(mock->fail_delete_encoder)
        return ESP_FAIL;
    handle->allocated = false;
    return ESP_OK;
}

esp_err_t rmt_new_sync_manager(const rmt_sync_manager_config_t *config, rmt_sync_manager_handle_t *handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(config->array_size > 1u && !mock->sync.allocated, __FILE__, __LINE__);
    mock->sync.allocated = true;
    mock->sync_created++;
    *handle = &mock->sync;
    return ESP_OK;
}

esp_err_t rmt_del_sync_manager(rmt_sync_manager_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->sync && mock->sync.allocated, __FILE__, __LINE__);
    if(mock->fail_delete_sync)
        return ESP_FAIL;
    mock->sync.allocated = false;
    return ESP_OK;
}

esp_err_t rmt_sync_reset(rmt_sync_manager_handle_t handle)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(handle == &mock->sync && mock->sync.allocated, __FILE__, __LINE__);
    return ESP_OK;
}

esp_err_t rmt_transmit(rmt_channel_handle_t channel, rmt_encoder_handle_t encoder, const void *payload, size_t length,
    const rmt_transmit_config_t *config)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(
        channel->enabled && encoder->allocated && mock->motors_enabled && channel->pending == NULL, __FILE__, __LINE__);
    kct_unit_test_check(length == sizeof(rmt_symbol_word_t) && config->loop_count == 0, __FILE__, __LINE__);
    channel->pending = payload;
    mock->transmitted++;
    return ESP_OK;
}

esp_err_t rmt_tx_wait_all_done(rmt_channel_handle_t channel, int timeout)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(timeout == 1000 && channel->pending != NULL, __FILE__, __LINE__);
    if(mock->fail_wait)
        return ESP_ERR_TIMEOUT;
    kct_unit_test_check(channel->pending->duration0 == 2u && channel->pending->duration1 == 18u, __FILE__, __LINE__);
    channel->pending = NULL;
    mock->completed++;
    return ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    kct_unit_test_check(pin == 3 || pin == 4, __FILE__, __LINE__);
    kct_unit_test_check(level == 0u, __FILE__, __LINE__);
    return ESP_OK;
}

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    kct_unit_test_check(pin == 3 || pin == 4, __FILE__, __LINE__);
    kct_unit_test_check(mode == GPIO_MODE_OUTPUT, __FILE__, __LINE__);
    return ESP_OK;
}

void esp_rom_delay_us(uint32_t delay)
{
    (void)delay;
}

esp_err_t kct_cnc_shield_set_motors_enabled(kct_cnc_shield *shield, bool enabled)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_unit_test_check(shield != NULL, __FILE__, __LINE__);
    mock->motors_enabled = enabled;
    return ESP_OK;
}

esp_err_t kct_cnc_shield_set_axis_direction(kct_cnc_shield *shield, kct_cnc_axis axis, bool positive)
{
    (void)shield;
    (void)axis;
    (void)positive;
    return ESP_OK;
}

esp_err_t kct_cnc_shield_read_minimum_limit(kct_cnc_shield *shield, kct_cnc_axis axis, bool *active)
{
    (void)shield;
    (void)axis;
    *active = false;
    return ESP_OK;
}

esp_err_t kct_cnc_shield_read_maximum_limit(kct_cnc_shield *shield, kct_cnc_axis axis, bool *active)
{
    return kct_cnc_shield_read_minimum_limit(shield, axis, active);
}

esp_err_t kct_cnc_shield_pulse_axis(kct_cnc_shield *shield, kct_cnc_axis axis)
{
    (void)shield;
    (void)axis;
    return ESP_ERR_NOT_SUPPORTED;
}

int main(void)
{
    kct_test_fixture *mock = kct_get_fixture();
    kct_cnc_shield shield = {.initialized = true};
    shield.configuration.step_pulse_high_microseconds = 2u;
    shield.configuration.x_axis.axis_enabled = true;
    shield.configuration.y_axis.axis_enabled = true;
    shield.configuration.x_axis.step_gpio_number = 3;
    shield.configuration.y_axis.step_gpio_number = 4;
    shield.configuration.x_axis.minimum_limit_gpio_number = 5;
    shield.configuration.x_axis.maximum_limit_gpio_number = 6;
    shield.configuration.y_axis.minimum_limit_gpio_number = 7;
    shield.configuration.y_axis.maximum_limit_gpio_number = 8;
    const int32_t steps[4] = {3, 2, 0, 0};
    const int32_t single[4] = {3, 0, 0, 0};

    for(unsigned scenario = 0u; scenario < 7u; scenario++)
    {
        kct_cnc_motion motion = {0};
        kct_unit_test_check(kct_cnc_motion_initialize(&motion, &shield) == ESP_OK, __FILE__, __LINE__);
        kct_unit_test_check(kct_cnc_motion_set_direction(&motion, KCT_CNC_AXIS_X, true) == ESP_OK, __FILE__, __LINE__);
        kct_unit_test_check(kct_cnc_motion_set_direction(&motion, KCT_CNC_AXIS_Y, true) == ESP_OK, __FILE__, __LINE__);
        kct_unit_test_check(kct_cnc_motion_arm(&motion) == ESP_OK, __FILE__, __LINE__);
        kct_unit_test_check(
            kct_cnc_motion_run_hardware_line(&motion, single, 20u, 20u, 0u) == ESP_ERR_INVALID_ARG, __FILE__, __LINE__);
        mock->transmitted = mock->completed = mock->sync_created = 0u;

        mock->fail_wait = mock->fail_disable = scenario == 1u;
        mock->fail_delete_channel = scenario == 2u;
        mock->fail_delete_encoder = scenario == 3u;
        mock->fail_delete_sync = scenario == 4u;
        mock->fail_encoder = scenario == 5u;
        const bool multi = scenario == 4u || scenario == 6u;
        esp_err_t result = multi ? kct_cnc_motion_run_hardware_line(&motion, steps, 20u, 20u, 0u) :
            kct_cnc_motion_run_hardware_steps(&motion, KCT_CNC_AXIS_X, 3u, 20u);
        if(scenario == 0u || scenario == 6u)
        {
            kct_unit_test_check(
                result == ESP_OK && mock->allocations == 0u && motion.hardware_group == NULL, __FILE__, __LINE__);
            kct_unit_test_check(
                mock->transmitted == (multi ? 6u : 3u) && mock->completed == mock->transmitted, __FILE__, __LINE__);
            kct_unit_test_check(mock->sync_created == (multi ? 1u : 0u), __FILE__, __LINE__);
        }
        else
        {
            kct_unit_test_check(result != ESP_OK && !mock->motors_enabled && motion.fault_latched, __FILE__, __LINE__);
            if(scenario != 5u)
            {
                kct_unit_test_check(
                    mock->allocations == 1u && motion.hardware_group != NULL && motion.hardware_cleanup_failed,
                    __FILE__, __LINE__);
                kct_unit_test_check(kct_cnc_motion_arm(&motion) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
                kct_unit_test_check(kct_cnc_motion_clear_fault(&motion) == ESP_ERR_INVALID_STATE, __FILE__, __LINE__);
                kct_unit_test_check(
                    kct_cnc_motion_deinitialize(&motion) != ESP_OK && mock->allocations == 1u, __FILE__, __LINE__);
                if(scenario == 1u)
                {
                    // The call's stack is gone, but the live driver's borrowed data must remain valid.
                    kct_unit_test_check(mock->channels[0].pending != NULL &&
                            mock->channels[0].pending->duration0 == 2u && mock->channels[0].pending->duration1 == 18u,
                        __FILE__, __LINE__);
                }
            }
        }
        mock->fail_wait = mock->fail_disable = mock->fail_delete_channel = mock->fail_delete_encoder =
            mock->fail_delete_sync = mock->fail_encoder = false;
        kct_unit_test_check(kct_cnc_motion_deinitialize(&motion) == ESP_OK, __FILE__, __LINE__);
        kct_unit_test_check(
            !mock->motors_enabled && mock->allocations == 0u && motion.shield == NULL, __FILE__, __LINE__);
    }
    return EXIT_SUCCESS;
}

// End of file.
