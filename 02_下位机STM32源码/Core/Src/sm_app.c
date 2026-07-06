#include "sm_app.h"
#include <string.h>

static void sm_app_on_start_sample(void *user_context)
{
    SM_App_StartSampling((SmApp *)user_context);
}

static void sm_app_on_stop_sample(void *user_context)
{
    SM_App_StopSampling((SmApp *)user_context);
}

static void sm_app_on_heartbeat(void *user_context)
{
    SmApp *app = (SmApp *)user_context;
    app->heartbeat_pending = 1u;
}

static void sm_app_on_unknown_command(uint8_t command, const uint8_t *data, uint8_t length, void *user_context)
{
    (void)command;
    (void)data;
    (void)length;
    (void)user_context;
}

void SM_App_Init(SmApp *app,
                 UART_HandleTypeDef *huart,
                 ADC_HandleTypeDef *hadc,
                 uint32_t sample_period_ms)
{
    SmProtocolCallbacks callbacks;

    memset(app, 0, sizeof(*app));

    app->huart = huart;
    app->hadc = hadc;
    app->sample_period_ms = sample_period_ms;
    app->sample_enabled = 0u;

    callbacks.on_start_sample = sm_app_on_start_sample;
    callbacks.on_stop_sample = sm_app_on_stop_sample;
    callbacks.on_heartbeat = sm_app_on_heartbeat;
    callbacks.on_unknown_command = sm_app_on_unknown_command;

    SM_Protocol_Init(&app->parser, &callbacks, app);
}

void SM_App_StartSampling(SmApp *app)
{
    app->sample_enabled = 1u;
    app->last_sample_tick_ms = app->timestamp_ms;
}

void SM_App_StopSampling(SmApp *app)
{
    app->sample_enabled = 0u;
    app->sample_due = 0u;
}

void SM_App_On1msTick(SmApp *app)
{
    app->timestamp_ms++;

    if (!app->sample_enabled) {
        return;
    }

    if ((app->timestamp_ms - app->last_sample_tick_ms) >= app->sample_period_ms) {
        app->last_sample_tick_ms = app->timestamp_ms;
        app->sample_due = 1u;
    }
}

void SM_App_OnAdcDmaComplete(SmApp *app)
{
    app->latest_adc1 = app->adc_dma_buffer[0];
    app->latest_adc2 = app->adc_dma_buffer[1];
    app->adc_busy = 0u;
    app->tx_pending = 1u;
}

void SM_App_OnUartByte(SmApp *app, uint8_t byte)
{
    SM_Protocol_InputByte(&app->parser, byte);
}

void SM_App_Process(SmApp *app)
{
    if (app->sample_due && !app->adc_busy) {
        app->sample_due = 0u;
        app->adc_busy = 1u;

        if (HAL_ADC_Start_DMA(app->hadc, (uint32_t *)app->adc_dma_buffer, 2) != HAL_OK) {
            app->adc_busy = 0u;
        }
    }

    if (app->tx_pending) {
        app->tx_pending = 0u;
        (void)HAL_ADC_Stop_DMA(app->hadc);
        (void)SM_Protocol_SendAdcPacket(app->huart,
                                        app->latest_adc1,
                                        app->latest_adc2,
                                        app->timestamp_ms);
    }

    if (app->heartbeat_pending) {
        app->heartbeat_pending = 0u;
        (void)SM_Protocol_SendHeartbeatFrame(app->huart);
    }
}
