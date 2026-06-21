#include "FunMain.h"
#include "stm32f1xx_hal.h"
#include "bsp_oled.h"
#include "wifi.h"
#include <string.h>
#include <stdio.h>
#include "funuart.h"
#include "msg.h"


extern I2C_HandleTypeDef hi2c1;			/* OLED使用的I2C */



// 初始化函数
void vFunInit(void) {
    // 初始化
    OLED_Init(&hi2c1);
		vMsgInit();
		vFunUartReceiveInit();
		WIFI_Init();
	
    OLED_Clear();
		OLED_DrawMixedString(0,0,"111",16,0);
    OLED_Update();

		printf("HAL BRR = 0x%04X\r\n", USART3->BRR);
		printf("PCLK1 = %d Hz\r\n", HAL_RCC_GetPCLK1Freq());
		printf("你好\r\n");
//	WIFI_Exit_Transparent();
    WIFI_Subscribe("name");// 订阅你的主题;
}


// 主循环：按步骤执行，每步完成后显示结果并延时进入下一步
void vFunLoop(void) {
				OLED_Clear();
        OLED_DrawMixedString(0, 0, "111222",16,0);
        OLED_Update();
}


