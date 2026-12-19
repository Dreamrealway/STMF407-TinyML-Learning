#include "sys.h"
#include "usart.h"

#if SYSTEM_SUPPORT_OS
#include "FreeRTOS.h"
#endif

//////////////////////////////////////////////////////////////////
#if EN_USART1_RX
u8 USART_RX_BUF[USART_REC_LEN];
u16 USART_RX_STA = 0;

// HAL 库的 UART 句柄（供 printf 和中断使用）
UART_HandleTypeDef huart1;

// printf 重定向（HAL 版，不用半主机）
#if 1
#include <stdio.h>
#ifdef __GNUC__
int __io_putchar(int ch)
#else
int fputc(int ch, FILE *f)
#endif
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 0xFFFF);
    return ch;
}

#include <unistd.h>
__attribute__((weak)) int _write(int file, char *ptr, int len)
{
    int DataIdx;
    for (DataIdx = 0; DataIdx < len; DataIdx++)
    {
        __io_putchar(*ptr++);
    }
    return len;
}
#endif

// 接收单字节用的临时变量
static uint8_t rx_byte;

// 初始化 IO 串口1
// bound: 波特率
void uart_init(u32 bound)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 1. 使能时钟
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART1_CLK_ENABLE();

    // 2. 配置 PA9(TX) 和 PA10(RX) 复用功能
    GPIO_InitStruct.Pin       = GPIO_PIN_9 | GPIO_PIN_10;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 3. 配置 UART1 参数
    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = bound;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;

    HAL_UART_Init(&huart1);

#if EN_USART1_RX
    // 4. 开启接收中断（每次收 1 字节，收到后进回调）
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);

    // 5. 配置 NVIC（注意：优先级分组要和 main 里设置的一致，这里是分组 4）
    HAL_NVIC_SetPriority(USART1_IRQn, 3, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
#endif
}

// HAL 库的中断服务函数统一调用 HAL_UART_IRQHandler
void USART1_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart1);
}

// 接收完成回调：每收到 1 字节就进这里
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        u8 Res = rx_byte;

        if ((USART_RX_STA & 0x8000) == 0) // 接收未完成
        {
            if (USART_RX_STA & 0x4000) // 接收到了 0x0d
            {
                if (Res != 0x0a) USART_RX_STA = 0; // 接收错误，重新开始
                else             USART_RX_STA |= 0x8000; // 接收完成
            }
            else // 还没收到 0x0D
            {
                if (Res == 0x0d) USART_RX_STA |= 0x4000;
                else
                {
                    USART_RX_BUF[USART_RX_STA & 0X3FFF] = Res;
                    USART_RX_STA++;
                    if (USART_RX_STA > (USART_REC_LEN - 1)) USART_RX_STA = 0;
                }
            }
        }

        // 重新挂起接收中断，等待下一字节
        HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
    }
}
#endif