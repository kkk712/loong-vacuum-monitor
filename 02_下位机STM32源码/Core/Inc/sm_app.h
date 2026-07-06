#ifndef SM_APP_H
#define SM_APP_H

#include "sm_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    UART_HandleTypeDef *huart;
    ADC_HandleTypeDef *hadc;

    SmProtocolParser parser;

    uint16_t adc_dma_buffer[2];
    uint16_t latest_adc1;
    uint16_t latest_adc2;

    volatile uint8_t sample_enabled;
    volatile uint8_t sample_due;
    volatile uint8_t adc_busy;
    volatile uint8_t tx_pending;
    volatile uint8_t heartbeat_pending;

    volatile uint32_t timestamp_ms;
    uint32_t sample_period_ms;
    uint32_t last_sample_tick_ms;
} SmApp;

void SM_App_Init(SmApp *app,
                 UART_HandleTypeDef *huart,
                 ADC_HandleTypeDef *hadc,
                 uint32_t sample_period_ms);

void SM_App_On1msTick(SmApp *app);
void SM_App_OnAdcDmaComplete(SmApp *app);
void SM_App_OnUartByte(SmApp *app, uint8_t byte);
void SM_App_Process(SmApp *app);

void SM_App_StartSampling(SmApp *app);
void SM_App_StopSampling(SmApp *app);

#ifdef __cplusplus
}
#endif

#endif
