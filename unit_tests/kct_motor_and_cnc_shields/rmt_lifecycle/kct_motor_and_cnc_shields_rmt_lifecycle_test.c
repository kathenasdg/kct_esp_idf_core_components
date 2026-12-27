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

#define CHECK(condition) kct_unit_test_check((condition), __FILE__, __LINE__)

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

static struct mock_rmt_channel channels[4];
static struct mock_rmt_encoder encoders[4];
static struct mock_rmt_sync sync;
static bool motors_enabled, fail_wait, fail_disable, fail_delete_channel, fail_delete_encoder, fail_delete_sync,
    fail_encoder;
static size_t allocations, transmitted, completed, sync_created;

void *heap_caps_malloc(size_t size, uint32_t caps)
{
    CHECK((caps & MALLOC_CAP_INTERNAL) != 0u);
    void *p = malloc(size);
    CHECK(p != NULL);
    allocations++;
    return p;
}

void heap_caps_free(void *p)
{
    CHECK(allocations == 1u);
    for(size_t i = 0u; i < 4u; i++)
    {
        CHECK(!channels[i].allocated && channels[i].pending == NULL);
        CHECK(!encoders[i].allocated);
    }
    CHECK(!sync.allocated);
    allocations--;
    free(p);
}

esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t *config, rmt_channel_handle_t *handle)
{
    CHECK(config->resolution_hz == 1000000u);
    for(size_t i = 0u; i < 4u; i++)
    {
        if(!channels[i].allocated)
        {
            channels[i].allocated = true;
            *handle = &channels[i];
            return ESP_OK;
        }
    }
    return ESP_ERR_NO_MEM;
}

esp_err_t rmt_new_copy_encoder(const rmt_copy_encoder_config_t *config, rmt_encoder_handle_t *handle)
{
    (void)config;
    if(fail_encoder)
        return ESP_ERR_NO_MEM;
    for(size_t i = 0u; i < 4u; i++)
    {
        if(!encoders[i].allocated)
        {
            encoders[i].allocated = true;
            *handle = &encoders[i];
            return ESP_OK;
        }
    }
    return ESP_ERR_NO_MEM;
}

esp_err_t rmt_enable(rmt_channel_handle_t handle)
{
    CHECK(handle->allocated && !handle->enabled);
    handle->enabled = true;
    return ESP_OK;
}

esp_err_t rmt_disable(rmt_channel_handle_t handle)
{
    CHECK(handle->allocated && handle->enabled);
    if(fail_disable)
        return ESP_FAIL;
    handle->enabled = false;
    handle->pending = NULL;
    return ESP_OK;
}

esp_err_t rmt_del_channel(rmt_channel_handle_t handle)
{
    CHECK(handle->allocated && !handle->enabled && handle->pending == NULL && !sync.allocated);
    if(fail_delete_channel)
        return ESP_FAIL;
    handle->allocated = false;
    return ESP_OK;
}

esp_err_t rmt_del_encoder(rmt_encoder_handle_t handle)
{
    CHECK(handle->allocated);
    if(fail_delete_encoder)
        return ESP_FAIL;
    handle->allocated = false;
    return ESP_OK;
}

esp_err_t rmt_new_sync_manager(const rmt_sync_manager_config_t *config, rmt_sync_manager_handle_t *handle)
{
    CHECK(config->array_size > 1u && !sync.allocated);
    sync.allocated = true;
    sync_created++;
    *handle = &sync;
    return ESP_OK;
}

esp_err_t rmt_del_sync_manager(rmt_sync_manager_handle_t handle)
{
    CHECK(handle == &sync && sync.allocated);
    if(fail_delete_sync)
        return ESP_FAIL;
    sync.allocated = false;
    return ESP_OK;
}

esp_err_t rmt_sync_reset(rmt_sync_manager_handle_t handle)
{
    CHECK(handle == &sync && sync.allocated);
    return ESP_OK;
}

esp_err_t rmt_transmit(rmt_channel_handle_t channel, rmt_encoder_handle_t encoder, const void *payload, size_t length,
    const rmt_transmit_config_t *config)
{
    CHECK(channel->enabled && encoder->allocated && motors_enabled && channel->pending == NULL);
    CHECK(length == sizeof(rmt_symbol_word_t) && config->loop_count == 0);
    channel->pending = payload;
    transmitted++;
    return ESP_OK;
}

esp_err_t rmt_tx_wait_all_done(rmt_channel_handle_t channel, int timeout)
{
    CHECK(timeout == 1000 && channel->pending != NULL);
    if(fail_wait)
        return ESP_ERR_TIMEOUT;
    CHECK(channel->pending->duration0 == 2u && channel->pending->duration1 == 18u);
    channel->pending = NULL;
    completed++;
    return ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, unsigned level)
{
    CHECK(pin == 3 || pin == 4);
    CHECK(level == 0u);
    return ESP_OK;
}

esp_err_t gpio_set_direction(gpio_num_t pin, int mode)
{
    CHECK(pin == 3 || pin == 4);
    CHECK(mode == GPIO_MODE_OUTPUT);
    return ESP_OK;
}

void esp_rom_delay_us(uint32_t delay)
{
    (void)delay;
}

esp_err_t kct_cnc_shield_set_motors_enabled(kct_cnc_shield *shield, bool enabled)
{
    CHECK(shield != NULL);
    motors_enabled = enabled;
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
        CHECK(kct_cnc_motion_initialize(&motion, &shield) == ESP_OK);
        CHECK(kct_cnc_motion_set_direction(&motion, KCT_CNC_AXIS_X, true) == ESP_OK);
        CHECK(kct_cnc_motion_set_direction(&motion, KCT_CNC_AXIS_Y, true) == ESP_OK);
        CHECK(kct_cnc_motion_arm(&motion) == ESP_OK);
        CHECK(kct_cnc_motion_run_hardware_line(&motion, single, 20u, 20u, 0u) == ESP_ERR_INVALID_ARG);
        transmitted = completed = sync_created = 0u;

        fail_wait = fail_disable = scenario == 1u;
        fail_delete_channel = scenario == 2u;
        fail_delete_encoder = scenario == 3u;
        fail_delete_sync = scenario == 4u;
        fail_encoder = scenario == 5u;
        const bool multi = scenario == 4u || scenario == 6u;
        esp_err_t result = multi ? kct_cnc_motion_run_hardware_line(&motion, steps, 20u, 20u, 0u) :
            kct_cnc_motion_run_hardware_steps(&motion, KCT_CNC_AXIS_X, 3u, 20u);
        if(scenario == 0u || scenario == 6u)
        {
            CHECK(result == ESP_OK && allocations == 0u && motion.hardware_group == NULL);
            CHECK(transmitted == (multi ? 6u : 3u) && completed == transmitted);
            CHECK(sync_created == (multi ? 1u : 0u));
        }
        else
        {
            CHECK(result != ESP_OK && !motors_enabled && motion.fault_latched);
            if(scenario != 5u)
            {
                CHECK(allocations == 1u && motion.hardware_group != NULL && motion.hardware_cleanup_failed);
                CHECK(kct_cnc_motion_arm(&motion) == ESP_ERR_INVALID_STATE);
                CHECK(kct_cnc_motion_clear_fault(&motion) == ESP_ERR_INVALID_STATE);
                CHECK(kct_cnc_motion_deinitialize(&motion) != ESP_OK && allocations == 1u);
                if(scenario == 1u)
                {
                    // The call's stack is gone, but the live driver's borrowed data must remain valid.
                    CHECK(channels[0].pending != NULL && channels[0].pending->duration0 == 2u &&
                        channels[0].pending->duration1 == 18u);
                }
            }
        }
        fail_wait = fail_disable = fail_delete_channel = fail_delete_encoder = fail_delete_sync = fail_encoder = false;
        CHECK(kct_cnc_motion_deinitialize(&motion) == ESP_OK);
        CHECK(!motors_enabled && allocations == 0u && motion.shield == NULL);
    }
    return EXIT_SUCCESS;
}

// End of file.
