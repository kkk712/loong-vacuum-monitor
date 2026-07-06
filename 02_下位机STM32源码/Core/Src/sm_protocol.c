#include "sm_protocol.h"
#include <string.h>

static uint8_t sm_protocol_calculate_checksum(const uint8_t *data, uint8_t length)
{
    uint8_t sum = 0;
    for (uint8_t i = 0; i < length; ++i) {
        sum = (uint8_t)(sum + data[i]);
    }
    return sum;
}

static void sm_protocol_dispatch_frame(SmProtocolParser *parser)
{
    switch ((SmCommandType)parser->command) {
    case SM_CMD_START_SAMPLE:
        if (parser->callbacks.on_start_sample != NULL) {
            parser->callbacks.on_start_sample(parser->user_context);
        }
        break;

    case SM_CMD_STOP_SAMPLE:
        if (parser->callbacks.on_stop_sample != NULL) {
            parser->callbacks.on_stop_sample(parser->user_context);
        }
        break;

    case SM_CMD_HEARTBEAT:
        if (parser->callbacks.on_heartbeat != NULL) {
            parser->callbacks.on_heartbeat(parser->user_context);
        }
        break;

    default:
        if (parser->callbacks.on_unknown_command != NULL) {
            parser->callbacks.on_unknown_command(parser->command,
                                                 parser->data,
                                                 parser->length,
                                                 parser->user_context);
        }
        break;
    }
}

void SM_Protocol_Reset(SmProtocolParser *parser)
{
    parser->state = SM_RX_WAIT_HEADER1;
    parser->length = 0;
    parser->command = 0;
    parser->data_index = 0;
    parser->checksum = 0;
    parser->expected_checksum = 0;
    memset(parser->data, 0, sizeof(parser->data));
}

void SM_Protocol_Init(SmProtocolParser *parser, const SmProtocolCallbacks *callbacks, void *user_context)
{
    memset(parser, 0, sizeof(*parser));
    if (callbacks != NULL) {
        parser->callbacks = *callbacks;
    }
    parser->user_context = user_context;
    SM_Protocol_Reset(parser);
}

void SM_Protocol_InputByte(SmProtocolParser *parser, uint8_t byte)
{
    switch (parser->state) {
    case SM_RX_WAIT_HEADER1:
        if (byte == SM_FRAME_HEADER_1) {
            parser->state = SM_RX_WAIT_HEADER2;
        }
        break;

    case SM_RX_WAIT_HEADER2:
        if (byte == SM_FRAME_HEADER_2) {
            parser->state = SM_RX_WAIT_LENGTH;
        } else {
            SM_Protocol_Reset(parser);
        }
        break;

    case SM_RX_WAIT_LENGTH:
        if (byte > SM_PROTOCOL_MAX_DATA_LEN) {
            SM_Protocol_Reset(parser);
            break;
        }
        parser->length = byte;
        parser->checksum = byte;
        parser->state = SM_RX_WAIT_COMMAND;
        break;

    case SM_RX_WAIT_COMMAND:
        parser->command = byte;
        parser->checksum = (uint8_t)(parser->checksum + byte);
        parser->data_index = 0;
        parser->state = (parser->length == 0u) ? SM_RX_WAIT_CHECKSUM : SM_RX_WAIT_DATA;
        break;

    case SM_RX_WAIT_DATA:
        parser->data[parser->data_index++] = byte;
        parser->checksum = (uint8_t)(parser->checksum + byte);
        if (parser->data_index >= parser->length) {
            parser->state = SM_RX_WAIT_CHECKSUM;
        }
        break;

    case SM_RX_WAIT_CHECKSUM:
        parser->expected_checksum = byte;
        parser->state = SM_RX_WAIT_TAIL;
        break;

    case SM_RX_WAIT_TAIL:
        if ((byte == SM_FRAME_TAIL) && (parser->expected_checksum == parser->checksum)) {
            sm_protocol_dispatch_frame(parser);
        }
        SM_Protocol_Reset(parser);
        break;

    default:
        SM_Protocol_Reset(parser);
        break;
    }
}

static HAL_StatusTypeDef sm_protocol_send_frame(UART_HandleTypeDef *huart,
                                                uint8_t command,
                                                const uint8_t *payload,
                                                uint8_t payload_len)
{
    uint8_t frame[2 + 1 + 1 + SM_PROTOCOL_MAX_DATA_LEN + 1 + 1];
    uint8_t index = 0;

    frame[index++] = SM_FRAME_HEADER_1;
    frame[index++] = SM_FRAME_HEADER_2;
    frame[index++] = payload_len;
    frame[index++] = command;

    for (uint8_t i = 0; i < payload_len; ++i) {
        frame[index++] = payload[i];
    }

    frame[index++] = sm_protocol_calculate_checksum(&frame[2], (uint8_t)(payload_len + 2u));
    frame[index++] = SM_FRAME_TAIL;

    return HAL_UART_Transmit(huart, frame, index, 50);
}

HAL_StatusTypeDef SM_Protocol_SendAdcPacket(UART_HandleTypeDef *huart,
                                            uint16_t adc1,
                                            uint16_t adc2,
                                            uint32_t timestamp_ms)
{
    uint8_t payload[8];

    payload[0] = (uint8_t)(adc1 & 0xFFu);
    payload[1] = (uint8_t)((adc1 >> 8) & 0xFFu);
    payload[2] = (uint8_t)(adc2 & 0xFFu);
    payload[3] = (uint8_t)((adc2 >> 8) & 0xFFu);
    payload[4] = (uint8_t)(timestamp_ms & 0xFFu);
    payload[5] = (uint8_t)((timestamp_ms >> 8) & 0xFFu);
    payload[6] = (uint8_t)((timestamp_ms >> 16) & 0xFFu);
    payload[7] = (uint8_t)((timestamp_ms >> 24) & 0xFFu);

    return sm_protocol_send_frame(huart, (uint8_t)SM_CMD_ADC_DATA, payload, sizeof(payload));
}

HAL_StatusTypeDef SM_Protocol_SendHeartbeatFrame(UART_HandleTypeDef *huart)
{
    return sm_protocol_send_frame(huart, (uint8_t)SM_CMD_HEARTBEAT, NULL, 0);
}
