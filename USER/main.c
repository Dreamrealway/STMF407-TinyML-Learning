#include "main.h"
#include "sys.h"
#include "delay.h"
#include "usart.h"
#include "led.h"
#include "key.h"
#include "lcd.h"
#include "touch.h"
#include "sram.h"
#include "FreeRTOS.h"
#include "task.h"

int main(void)
{ 
    HAL_Init();                   	//初始化HAL库    
	HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);//设置系统中断优先级分组4
    Stm32_Clock_Init(336,8,2,7);  	//设置时钟,168Mhz
	delay_init(168);               	//初始化延时函数
	uart_init(115200);             	//初始化USART
	printf("LCD_Init\r\n");
	LED_Init();						//初始化LED	
	KEY_Init();						//初始化KEY
	printf("KEY_Init\r\n");
 	LCD_Init();           			//初始化LCD
	printf("LCDLOCK_Init\r\n");
	lcd_lock_init();
	printf("TOUCH_Init\r\n");
	tp_dev.init();				    //触摸屏初始化 
	printf("SRAM_Init\r\n");
	SRAM_Init();					//初始化外部SRAM 
	
  	POINT_COLOR = RED;
	LCD_ShowString(30,50,200,16,16,(u8*)"Explorer STM32F4");	
	LCD_ShowString(30,70,240,16,16,(u8*)"TOUCH TEST AND TINYML TEST");	
	LCD_ShowString(30,90,200,16,16,(u8*)"USING ATOM@ALIENTEK");
	LCD_ShowString(30,110,200,16,16,(u8*)"2026/10/20");	 		
	delay_ms(1000);	

	while (1) {}            // 正常情况下不会执行到这里
}
