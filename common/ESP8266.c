#include "ESP8266.h"
#include "cmsis_os2.h"
#include "Com_debug.h"
#include "OLED.h"
#include <stdio.h>
#include <string.h>

uint8_t esp8266_rx_buffer[ESP8266_RX_BUFFER_SIZE];
volatile uint16_t esp8266_rx_len = 0;


/**
 * @description: 通过UART6向ESP8266发送AT指令
 * @param {const char} *cmd AT指令字符串
 * @return {*}
 */
void ESP8266_Send_Cmd(const char *cmd)
{
    HAL_UART_Transmit(&huart6, (uint8_t *)cmd, strlen(cmd), 1000);
}

/**
 * @description: 启动UART6中断接收，开始接收ESP8266返回的数据
 * @return {*}
 */
void ESP8266_Start_Receive(void)
{
    HAL_UART_Receive_IT(&huart6, &esp8266_rx_buffer[0], 1);
}

/**
 * @description: UART接收完成中断回调函数，链式接收ESP8266数据
 * @param {UART_HandleTypeDef} *huart UART句柄
 * @return {*}
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART6)
    {
        if (esp8266_rx_len < ESP8266_RX_BUFFER_SIZE - 1)
        {
            esp8266_rx_len++;
            HAL_UART_Receive_IT(&huart6, &esp8266_rx_buffer[esp8266_rx_len], 1);
        }
        else
        {
            HAL_UART_Receive_IT(&huart6, &esp8266_rx_buffer[0], 1);
            esp8266_rx_len = 0;
        }
    }
}

/**
 * @description: 打印ESP8266接收到的响应数据到串口1
 * @return {*}
 */
void ESP8266_Print_Response(void)
{
    HAL_UART_AbortReceive_IT(&huart6);
    if (esp8266_rx_len > 0)
    {
        esp8266_rx_buffer[esp8266_rx_len] = '\0';
        printf("[ESP8266] %s\r\n", (char *)esp8266_rx_buffer);
        esp8266_rx_len = 0;
    }
    ESP8266_Start_Receive();
}

/**
 * @description: 初始化ESP8266 MQTT网络连接
 * @param {OLED_DispHandleTypeDef} *holed: OLED句柄指针（用于显示初始化状态）
 * @return {*}
 */
void ESP8266_MQTT_Init(OLED_DispHandleTypeDef *holed)
{
	OLED_DispClear(holed);
    printf("--> Soft-resetting ESP8266...\r\n");

    OLED_DispDrawStringCentered(holed, 0, "ESP8266 Init");

    if (holed != NULL) {
        OLED_DispDrawString(holed, 0, 8, "ESP: Reset    ");
        OLED_DispRefresh(holed);
    }
    ESP8266_Send_Cmd("AT+RST\r\n");
    HAL_Delay(3000);
    ESP8266_Print_Response();

    Safe_Printf("--> Setting WiFi Mode to Station...\r\n");
    if (holed != NULL) {
        OLED_DispDrawString(holed, 0, 16, "WiFi: Mode... ");
        OLED_DispRefresh(holed);
    }
    ESP8266_Send_Cmd("AT+CWMODE=1\r\n");
    HAL_Delay(1000);
    ESP8266_Print_Response();

    Safe_Printf("--> Connecting to WiFi: Network243-2...\r\n");
    if (holed != NULL) {
        OLED_DispDrawString(holed, 0, 24, "WiFi: Connecting ");
        //OLED_DispRefresh(holed);
    }
    ESP8266_Send_Cmd("AT+CWJAP=\"YOUR_WIFI_SSID\",\"YOUR_WIFI_PASSWORD\"\r\n");
    HAL_Delay(8000);
    ESP8266_Print_Response();
    if (holed != NULL) {
        OLED_DispDrawString(holed, 0, 32, "WiFi: OK");
        OLED_DispRefresh(holed);
    }

    Safe_Printf("--> Configuring MQTT User Credentials...\r\n");
    ESP8266_Send_Cmd("AT+MQTTUSERCFG=0,1,\"YOUR_DEVICE_NAME\",\"YOUR_PRODUCT_ID\",\"YOUR_MQTT_TOKEN\",0,0,\"\"\r\n");
    HAL_Delay(3000);
    ESP8266_Print_Response();

    Safe_Printf("--> Connecting to OneNET MQTT Broker...\r\n");
    if (holed != NULL) {
        OLED_DispDrawString(holed, 0, 40, "MQTT: Connecting ");
        OLED_DispRefresh(holed);
    }
    ESP8266_Send_Cmd("AT+MQTTCONN=0,\"YOUR_MQTT_BROKER\",1883,1\r\n");
    HAL_Delay(5000);
    ESP8266_Print_Response();

    Safe_Printf("--> Subscribing to Reply Topic...\r\n");
    if (holed != NULL) {
        OLED_DispDrawString(holed, 0, 48, "MQTT: Sub");
        OLED_DispRefresh(holed);
    }
    ESP8266_Send_Cmd("AT+MQTTSUB=0,\"$sys/YOUR_PRODUCT_ID/YOUR_DEVICE/thing/property/post/reply\",0\r\n");
    HAL_Delay(2000);
    ESP8266_Print_Response();

    if (holed != NULL) {
        OLED_DispDrawString(holed, 0, 4, "System Ready ");
        OLED_DispDrawString(holed, 0, 8, "MQTT: OK      ");
        OLED_DispRefresh(holed);
        OLED_DispClear(holed);
    }

    Safe_Printf("=========================================\r\n");
    Safe_Printf("ESP8266 MQTT Network Initialization Done!\r\n");
    Safe_Printf("=========================================\r\n");
}

/**
 * @description: 向OneNET上报电机故障状态
 * @param {int} status 故障状态 (0=正常, 1=异常)
 * @return {*}
 */
void ESP8266_MQTT_Publish_Status(uint8_t is_anomaly, uint8_t similarity)
{
    char payload[200];
    char cmd[400];
    // 1. 组装 JSON 负载 (Payload) 

    snprintf(payload, sizeof(payload), 
             "{\\\"id\\\":\\\"123\\\"\\,\\\"version\\\":\\\"1.0\\\"\\,"
             "\\\"params1\\\":{\\\"motor_fault\\\":{\\\"value\\\":%d},"
             "\\\"params2\\\":{\\\"similarity \\\":{\\\"value\\\":%d}}}",
             is_anomaly, similarity);
    //2. 组装完整的 AT+MQTTPUB 命令
    snprintf(cmd, sizeof(cmd),
             "AT+MQTTPUB=0,\"$sys/YOUR_PRODUCT_ID/YOUR_DEVICE/thing/property/post\",\"%s\",0,0\r\n",
             payload);

    __HAL_UART_DISABLE_IT(&huart6, UART_IT_RXNE);
    ESP8266_Send_Cmd(cmd);
    osDelay(1000);
    __HAL_UART_ENABLE_IT(&huart6, UART_IT_RXNE);
} // 适当加大缓冲区，防止格式化拼接时溢出

    
    /*
    snprintf(payload, sizeof(payload), 
             "{\\\"id\\\":\\\"123\\\"\\,\\\"version\\\":\\\"1.0\\\"\\,\\\"params\\\":{\\\"motor_fault\\\":{\\\"value\\\":%d}}}", 
             status);
             
    snprintf(cmd, sizeof(cmd), 
             "AT+MQTTPUB=0,\"$sys/YOUR_PRODUCT_ID/YOUR_DEVICE/thing/property/post\",\"%s\",0,0\r\n", 
             payload);

    //Safe_Printf("--> Publishing fault status: %d...\r\n", status);
    // 1. 挂起中断接收，防止 HAL Lock 冲突
    HAL_UART_AbortReceive_IT(&huart6);
    // 2. 发送长指令
    ESP8266_Send_Cmd(cmd);
    // 3. 延时等待 ESP8266 处理和回复
    //osDelay(1000);
    // 4. 处理并恢复接收
    
    //ESP8266_Print_Response();
    //ESP8266_Start_Receive();
    */
