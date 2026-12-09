/*
 * main.h
 */

#ifdef __cplusplus
extern "C" {
#endif

extern void MX_USART3_UART_INIT(void);
extern void MX_USART2_UART_Init(void);
extern void MX_UART7_Init(void);

extern void MX_SPI4_Init(void);

void MX_USART3_UART_Init(void);
void MX_USART2_UART_Init(void);
void MX_UART7_Init(void);

/*
 * Need to wait until we get to the program loop before starting the
 * internal watch dog
 */
extern void MX_IWDG_Init();

#ifdef __cplusplus
}
#endif
