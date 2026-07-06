#ifndef SM_PROTOCOL_H
#define SM_PROTOCOL_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SM_FRAME_HEADER_1         0xAAu
#define SM_FRAME_HEADER_2         0x55u
#define SM_FRAME_TAIL             0x0Du
#define SM_PROTOCOL_MAX_DATA_LEN  32u

typedef enum {
    SM_CMD_ADC_DATA       = 0x01u,
    SM_CMD_HEARTBEAT      = 0x02u,
    SM_CMD_SET_PARAM      = 0x03u,
    SM_CMD_GET_PARAM      = 0x04u,
    SM_CMD_START_SAMPLE   = 0x05u,
    SM_CMD_STOP_SAMPLE    = 0x06u,
    SM_CMD_ACK            = 0x10u,
    SM_CMD_ERROR          = 0xFFu,
} SmCommandType;

typedef struct {
    uint16_t adc1;
    uint16_t adc2;
    uint32_t timestamp_ms;
} SmAdcPacket;

typedef void (*SmProtocolSimpleCallback)(void *user_context);
typedef void (*SmProtocolUnknownCallback)(uint8_t command, const uint8_t *data, uint8_t length, void *user_context);

typedef struct {
    SmProtocolSimpleCallback on_start_sample;
    SmProtocolSimpleCallback on_stop_sample;
    SmProtocolSimpleCallback on_heartbeat;
    SmProtocolUnknownCallback on_unknown_command;
} SmProtocolCallbacks;

typedef enum {
    SM_RX_WAIT_HEADER1 = 0,
    SM_RX_WAIT_HEADER2,
    SM_RX_WAIT_LENGTH,
    SM_RX_WAIT_COMMAND,
    SM_RX_WAIT_DATA,
    SM_RX_WAIT_CHECKSUM,
    SM_RX_WAIT_TAIL,
} SmProtocolRxState;

typedef struct {
    SmProtocolRxState state;
    SmProtocolCallbacks callbacks;
    void *user_context;
    uint8_t length;
    uint8_t command;
    uint8_t data[SM_PROTOCOL_MAX_DATA_LEN];
    uint8_t data_index;
    uint8_t checksum;
    uint8_t expected_checksum;
} SmProtocolParser;

void SM_Protocol_Init(SmProtocolParser *parser, const SmProtocolCallbacks *callbacks, void *user_context);
void SM_Protocol_Reset(SmProtocolParser *parser);
void SM_Protocol_InputByte(SmProtocolParser *parser, uint8_t byte);

HAL_StatusTypeDef SM_Protocol_SendAdcPacket(UART_HandleTypeDef *huart,
                                            uint16_t adc1,
                                            uint16_t adc2,
                                            uint32_t timestamp_ms);

HAL_StatusTypeDef SM_Protocol_SendHeartbeatFrame(UART_HandleTypeDef *huart);

#ifdef __cplusplus
}
#endif

#endif
