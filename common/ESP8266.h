#ifndef __ESP8266_H__
#define __ESP8266_H__

#include "main.h"
#include <stdint.h>
#include "OLED.h"

extern UART_HandleTypeDef huart6;

#define ESP8266_RX_BUFFER_SIZE 256

extern uint8_t esp8266_rx_buffer[ESP8266_RX_BUFFER_SIZE];
extern volatile uint16_t esp8266_rx_len;


void ESP8266_Send_Cmd(const char *cmd);
void ESP8266_Start_Receive(void);
void ESP8266_Print_Response(void);
void ESP8266_MQTT_Init(OLED_DispHandleTypeDef *holed);
void ESP8266_MQTT_Publish_Status(uint8_t is_anomaly, uint8_t similarity);

#endif
