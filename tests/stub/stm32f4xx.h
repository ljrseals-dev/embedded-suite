/* Host-side stub: only for `make check-stm32` (syntax check). NOT a real device header. */
#include <stdint.h>
typedef struct { volatile uint32_t MODER,OTYPER,OSPEEDR,PUPDR,IDR,ODR,BSRR,LCKR,AFR[2]; } GPIO_TypeDef;
typedef struct { volatile uint32_t SR,DR,BRR,CR1,CR2,CR3,GTPR; } USART_TypeDef;
typedef struct { volatile uint32_t CR1,CR2,SR,DR; } SPI_TypeDef;
typedef struct { volatile uint32_t AHB1ENR,APB1ENR,APB2ENR; } RCC_TypeDef;
typedef struct { volatile uint32_t CTRL,LOAD,VAL; } SysTick_Type;
extern GPIO_TypeDef *GPIOA; extern USART_TypeDef *USART2; extern SPI_TypeDef *SPI1;
extern RCC_TypeDef *RCC; extern SysTick_Type *SysTick;
#define RCC_APB1ENR_USART2EN 1u
#define RCC_APB2ENR_SPI1EN 1u
#define RCC_AHB1ENR_GPIOAEN 1u
#define USART_CR1_UE 1u
#define USART_CR1_TE 1u
#define USART_CR1_RE 1u
#define USART_SR_RXNE 1u
#define USART_SR_TXE 1u
#define USART_SR_TC 1u
#define SPI_CR1_MSTR 1u
#define SPI_CR1_SSM 1u
#define SPI_CR1_SSI 1u
#define SPI_CR1_BR_1 1u
#define SPI_CR1_SPE 1u
#define SPI_SR_TXE 1u
#define SPI_SR_RXNE 1u
#define SysTick_CTRL_CLKSOURCE_Msk 1u
#define SysTick_CTRL_TICKINT_Msk 1u
#define SysTick_CTRL_ENABLE_Msk 1u
