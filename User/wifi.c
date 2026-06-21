#include "wifi.h"
#include "funuart.h"
#include "msg.h"
#include "usart.h"

uint8_t  rx_buf[RX_BUF_SIZE] = {0};
uint16_t rx_cnt = 0;
uint8_t  rx_flag = 0;

static uint8_t rx_byte = 0;

/************************ 底层串口发送 ************************/
void WIFI_SendStr(char *str)
{
    HAL_UART_Transmit(&huart3, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);
}

/************************ AT指令发送工具 ************************/
uint8_t AT_SendCmd(char *cmd, char *ack, uint32_t timeout_ms)
{
    // 清空接收缓冲区并重置标志
    memset(rx_buf, 0, RX_BUF_SIZE);
    rx_cnt = 0;
    rx_flag = 0;   // 清除帧标志

    // 发送指令 + 换行
    char send_buf[256];
    sprintf(send_buf, "%s\r\n", cmd);
    WIFI_SendStr(send_buf);

    uint32_t start_tick = HAL_GetTick();
    while (HAL_GetTick() - start_tick < timeout_ms)
    {
        if (rx_flag)              // 收到完整一行（以 \n 结尾）
        {
            rx_flag = 0;          // 清除标志，准备接收下一行
            if (strstr((char*)rx_buf, ack) != NULL)
            {
                return 0;         // 找到期望的应答
            }
        }
        HAL_Delay(5);             // 避免忙等，释放CPU
    }
    return 1;                     // 超时未收到
}

/************************ WiFi状态查询 ************************/
uint8_t WIFI_CheckIP(void)
{
    // 清空缓冲区
    memset(rx_buf, 0, RX_BUF_SIZE);
    rx_cnt = 0;
    rx_flag = 0;

    WIFI_SendStr("AT+CIFSR\r\n");

    uint32_t start = HAL_GetTick();
    while (HAL_GetTick() - start < 300)   // 等待最多300ms
    {
        if (rx_flag)
        {
            rx_flag = 0;
            if (strstr((char*)rx_buf, "+CIFSR:STAIP,\"") != NULL)
            {
                return 1;   // 获取到IP
            }
        }
        HAL_Delay(2);
    }
    return 0;   // 未获取
}

/************************ WiFi初始化 ************************/
//void WIFI_Init(void)
//{
//    // 开启串口接收中断（每字节中断）
//    HAL_UART_Receive_IT(&huart3, &rx_byte, 1);
//    // 注意：不再使能空闲中断 (UART_IT_IDLE)  —— 已移除

//    HAL_Delay(2000);
//    printf("ESP8266初始化中...\r\n");

//    // 1. 先测AT，确认串口通不通
//    if (AT_SendCmd("AT", "OK", 1000) == 0)
//        printf("AT 响应正常\r\n");
//    else {
//        printf("AT 无响应，串口通信异常\r\n");
//        return; // 串口不通直接退出，后续操作无意义
//    }
//    // 轮询查询是否获得IP（每500ms一次，总超时30s）
//    uint32_t start = HAL_GetTick();
//    uint8_t got_ip = 0;
//    while (HAL_GetTick() - start < 30000)
//    {
//        if (WIFI_CheckIP())
//        {
//            got_ip = 1;
//            printf("WiFi已连接，IP已获取\r\n");
//            break;
//        }
//        HAL_Delay(500);
//    }

//    if (!got_ip)
//    {
//        printf("等待 WiFi IP 超时\r\n");
//        // 如需主动连接，可在此添加 AT+CWJAP_DEF 代码
//    }

//    HAL_Delay(200); // 稳定

//    // AT 测试
//    if (AT_SendCmd("AT", "OK", 1000) == 0)
//        printf("AT 响应正常\r\n");
//    else
//        printf("AT 无响应\r\n");

//    // 单连接模式
//    AT_SendCmd("AT+CIPMUX=0", "OK", 1000);
//    HAL_Delay(100);

//    // 连接 TCP 服务器
//    char cmd[128];
//    sprintf(cmd, "AT+CIPSTART=\"TCP\",\"%s\",%d", BEMFA_SERVER, BEMFA_PORT);
//    if (AT_SendCmd(cmd, "CONNECT", 5000) == 0)
//        printf("TCP 连接成功\r\n");
//    else
//        printf("TCP 连接失败\r\n");

//    // 开启透传模式
//    AT_SendCmd("AT+CIPMODE=1", "OK", 1000);
//    HAL_Delay(100);

//    // 进入透传
//    if (AT_SendCmd("AT+CIPSEND", ">", 1000) == 0)
//        printf("进入透传模式\r\n");

//    printf("ESP8266 初始化完成\r\n");
//}
void WIFI_Init(void)
{
    // 开启串口接收中断（每字节中断）
    HAL_UART_Receive_IT(&huart3, &rx_byte, 1);
    HAL_Delay(2000);  // 等待模块上电稳定

    printf("ESP8266 初始化中...\r\n");

    // 1. AT 测试，确认串口通信正常
    if (AT_SendCmd("AT", "OK", 1000) != 0) {
        printf("AT 无响应，串口通信异常\r\n");
        return;
    }
    printf("AT 测试成功\r\n");

    // 2. 复位模块
    if (AT_SendCmd("AT+RST", "OK", 2000) != 0) {
        printf("复位失败\r\n");
        return;
    }
    printf("复位成功，等待模块重启...\r\n");
    HAL_Delay(3000);  // 等待模块重启完成

    // 3. 设置 STA 模式（保存到 Flash）
    if (AT_SendCmd("AT+CWMODE_DEF=1", "OK", 1000) != 0) {
        printf("设置 STA 模式失败\r\n");
        return;
    }
    printf("STA 模式设置成功\r\n");

    // 4. 连接 WiFi（保存到 Flash）
    char cmd[128];
    sprintf(cmd, "AT+CWJAP_DEF=\"%s\",\"%s\"", WIFI_SSID, WIFI_PWD);
    if (AT_SendCmd(cmd, "OK", 15000) != 0) {
        printf("WiFi 连接失败\r\n");
        return;
    }
    printf("WiFi 连接指令已发送，等待获取 IP...\r\n");

    // 轮询检查是否获得 IP（总超时 30s）
    uint32_t start = HAL_GetTick();
    uint8_t got_ip = 0;
    while (HAL_GetTick() - start < 30000) {
        if (WIFI_CheckIP()) {
            got_ip = 1;
            printf("WiFi 已连接，IP 已获取\r\n");
            break;
        }
        HAL_Delay(500);
    }
    if (!got_ip) {
        printf("等待 WiFi IP 超时\r\n");
        return;
    }

    // 5. 单连接模式
    if (AT_SendCmd("AT+CIPMUX=0", "OK", 1000) != 0) {
        printf("设置单连接模式失败\r\n");
        return;
    }
    printf("单连接模式设置成功\r\n");

    // 6. 连接 TCP 服务器
    sprintf(cmd, "AT+CIPSTART=\"TCP\",\"%s\",%d", BEMFA_SERVER, BEMFA_PORT);
    if (AT_SendCmd(cmd, "CONNECT", 5000) != 0) {
        printf("TCP 连接失败\r\n");
        return;
    }
    printf("TCP 连接成功\r\n");

    // 7. 开启透传模式
    if (AT_SendCmd("AT+CIPMODE=1", "OK", 1000) != 0) {
        printf("设置透传模式失败\r\n");
        return;
    }
    printf("透传模式设置成功\r\n");

    // 8. 进入透传
    if (AT_SendCmd("AT+CIPSEND", ">", 1000) != 0) {
        printf("进入透传失败\r\n");
        return;
    }
    printf("进入透传模式成功\r\n");

    printf("ESP8266 初始化完成\r\n");
}

/**
 * @brief  退出ESP8266透传模式
 * @note   发送 "+++" 退出透传，回到普通AT指令模式
 *         退出后需等待至少500ms再发下一条AT指令
 *         透传连接仍然保持，可再次发送 AT+CIPSEND 重新进入透传
 * @retval 0: 退出成功   1: 退出失败（超时）
 */
uint8_t WIFI_Exit_Transparent(void)
{
    // 1. 清空缓冲区，避免残留数据干扰
    memset(rx_buf, 0, RX_BUF_SIZE);
    rx_cnt = 0;
    rx_flag = 0;

    // 2. 发送 "+++"（不带回车换行，必须是连续三个加号）
    HAL_UART_Transmit(&huart3, (uint8_t*)"+++", 3, HAL_MAX_DELAY);

    // 3. 等待模块退出透传，响应 "OK"（透传模式下会返回 OK）
    uint32_t start_tick = HAL_GetTick();
    while (HAL_GetTick() - start_tick < 1000)  // 超时1秒
    {
        if (rx_flag)
        {
            rx_flag = 0;
            // 检查是否收到 "OK" 或 "CLOSED"（连接可能已断开）
            if (strstr((char*)rx_buf, "OK") != NULL)
            {
                printf("退出透传成功\r\n");
                return 0;
            }
        }
        HAL_Delay(5);
    }

    printf("退出透传超时\r\n");
    return 1;  // 超时失败
}

/************************ 巴法云业务函数 ************************/
// 订阅主题
void WIFI_Subscribe(char *topic)
{
    char buf[256];
    sprintf(buf, "cmd=1&uid=%s&topic=%s\r\n", BEMFA_UID, topic);
    WIFI_SendStr(buf);
}

/**
  * @brief  订阅2个主题
  */
void Subscribe_Bemfa2(char *topic, char *topic1)
{
    char sendarr[256] = {0};
    sprintf(sendarr, "cmd=1&uid=%s&topic=%s,%s\r\n", BEMFA_UID, topic, topic1);
    WIFI_SendStr(sendarr);
}

/**
  * @brief  订阅5个主题
  */
void Subscribe_Bemfa5(char *topic, char *topic1, char *topic2, char *topic3, char *topic4)
{
    char sendarr[256] = {0};
    sprintf(sendarr, "cmd=1&uid=%s&topic=%s,%s,%s,%s,%s\r\n", BEMFA_UID, topic, topic1, topic2, topic3, topic4);
    WIFI_SendStr(sendarr);
}

// 发布消息
void WIFI_Publish(char *topic, char *msg)
{
    char buf[256];
    sprintf(buf, "cmd=2&uid=%s&topic=%s&msg=%s\r\n", BEMFA_UID, topic, msg);
    WIFI_SendStr(buf);
}

/**
  * @brief  发布5个整数参数的消息
  */
void Bafa_publish(char *topic, int msg1, int msg2, int msg3, uint8_t msg4, int msg5)
{
    char str[256] = {0};
    sprintf(str, "cmd=2&uid=%s&topic=%s&msg=#%d#%d#%d#%d#%d\r\n", 
            BEMFA_UID, topic, msg1, msg2, msg3, msg4, msg5);
    WIFI_SendStr(str);
}

/**
  * @brief  发布含浮点参数的消息
  */
void Bafa_publish1(char *topic, int msg1, int msg2, float msg3, int msg4)
{
    char str[256] = {0};
    sprintf(str, "cmd=2&uid=%s&topic=%s&msg=#%d#%d#%.2f#%d\r\n", 
            BEMFA_UID, topic, msg1, msg2, msg3, msg4);
    WIFI_SendStr(str);
}

/************************ 数据解析（主循环调用） ************************/
void WIFI_DataParse(void)
{
    if (rx_flag != 1) return;
    rx_flag = 0;   // 消费标志

    // 判断收到的是 on 还是 off
    if (strstr((char*)rx_buf, "on") != NULL)
    {
        printf("收到开灯指令\r\n");
        // HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);
    }
    else if (strstr((char*)rx_buf, "off") != NULL)
    {
        printf("收到关灯指令\r\n");
        // HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);
    }

    // 清空缓冲区
    memset(rx_buf, 0, RX_BUF_SIZE);
    rx_cnt = 0;
}

/************************ 中断处理函数 ************************/
// 每接收一个字节触发
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART3)
    {
        rx_buf[rx_cnt++] = rx_byte;
        if (rx_cnt >= RX_BUF_SIZE) rx_cnt = 0; // 溢出保护

        // 检测到换行符（\n），置位帧结束标志
        if (rx_byte == '\n')
        {
            rx_flag = 1;
        }

        // 重新开启接收中断
        HAL_UART_Receive_IT(&huart3, &rx_byte, 1);
    }
}

// 注意：原 USART3_IDLE_IRQHandler 函数已删除，不再使用空闲中断