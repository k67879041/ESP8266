#ifndef __WIFI_H
#define __WIFI_H

#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdio.h>
#include <stdint.h>

/************************ 用户配置参数 ************************/
#define WIFI_SSID     "abc"              // WiFi名称
#define WIFI_PWD      "abc12345678"     // WiFi密码
#define BEMFA_UID     "7a0875a865d5428cab3dd39cada9275a"  // 巴法云UID
#define BEMFA_SERVER  "bemfa.com"        // 巴法云服务器地址
#define BEMFA_PORT    8344                // 巴法云端口

#define RX_BUF_SIZE   512                 // 接收缓冲区大小
/*************************************************************/

extern uint8_t  rx_buf[RX_BUF_SIZE];
extern uint16_t rx_cnt;
extern uint8_t  rx_flag; // 1=一帧数据接收完成

extern UART_HandleTypeDef huart3;

/************************ 函数声明 ************************/
uint8_t AT_SendCmd(char *cmd, char *ack, uint32_t timeout_ms);
void WIFI_Init(void);                  // WiFi初始化：连WiFi+连服务器+进透传
void WIFI_SendStr(char *str);          // 透传发送字符串
uint8_t WIFI_Exit_Transparent(void);	 // 退出透传模式
void WIFI_Subscribe(char *topic);      // 订阅主题
void Subscribe_Bemfa(char *topic, char *topic1);
void Subscribe_Bemfa5(char *topic, char *topic1, char *topic2, char *topic3, char *topic4);
void WIFI_Publish(char *topic, char *msg); // 发布消息
void Bafa_publish(char *topic, int msg1, int msg2, int msg3, uint8_t msg4, int msg5);
void Bafa_publish1(char *topic, int msg1, int msg2, float msg3, int msg4);
void WIFI_DataParse(void);              // 接收数据解析（主循环调用）

//void USART3_IDLE_IRQHandler(void);     // 空闲中断处理（在串口3中断函数里调用）

#endif