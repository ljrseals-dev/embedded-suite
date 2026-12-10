/* STM32F4 register-level port (no HAL library needed, only the CMSIS device
 * header). Reference wiring (Nucleo-F446RE / F411 style, default 16 MHz HSI):
 *   USART2  PA2 (TX) / PA3 (RX)   115200 8N1   (ST-LINK virtual COM port)
 *   SPI1    PA5 SCK, PA6 MISO, PA7 MOSI, PA4 = /CS  -> W25Qxx NOR flash
 * Change PORT_CPU_HZ and the BRR/SPI divider if you configure a PLL. */
#include "hw_port.h"
#include "stm32f4xx.h"

#ifndef PORT_CPU_HZ
#define PORT_CPU_HZ 16000000u
#endif
#define BAUD 115200u
#define BOOT_WINDOW_MS 1500

static volatile uint32_t ms_ticks;
void SysTick_Handler(void) { ms_ticks++; }
static uint32_t millis(void) { return ms_ticks; }

/* ---------------- UART ---------------- */
static void uart_init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    GPIOA->MODER   = (GPIOA->MODER & ~((3u << 4) | (3u << 6))) | (2u << 4) | (2u << 6);
    GPIOA->AFR[0]  = (GPIOA->AFR[0] & ~((0xFu << 8) | (0xFu << 12))) | (7u << 8) | (7u << 12);
    GPIOA->PUPDR   = (GPIOA->PUPDR & ~(3u << 6)) | (1u << 6);          /* RX pull-up */
    USART2->BRR = (PORT_CPU_HZ + BAUD / 2u) / BAUD;                     /* oversampling 16 */
    USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

int port_uart_read(uint8_t *buf, int count, int timeout_ms) {
    int n = 0;
    uint32_t start = millis();
    while (n < count) {
        if (USART2->SR & USART_SR_RXNE) {
            buf[n++] = (uint8_t)USART2->DR;
            start = millis();               /* inter-byte timeout after the first */
            if (!(USART2->SR & USART_SR_RXNE)) break;   /* return what's buffered */
        } else if (n > 0) {
            break;
        } else if ((int32_t)(millis() - start) >= timeout_ms) {
            break;
        }
    }
    return n;
}

int port_uart_write(const uint8_t *buf, int count) {
    for (int i = 0; i < count; i++) {
        while (!(USART2->SR & USART_SR_TXE)) { }
        USART2->DR = buf[i];
    }
    while (!(USART2->SR & USART_SR_TC)) { }
    return count;
}

/* ---------------- SPI NOR flash (W25Qxx) ---------------- */
#define CS_LOW()  (GPIOA->BSRR = (1u << (4 + 16)))
#define CS_HIGH() (GPIOA->BSRR = (1u << 4))

static void spi_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    /* PA5/6/7 alternate function 5, PA4 output */
    GPIOA->MODER = (GPIOA->MODER & ~((3u<<8)|(3u<<10)|(3u<<12)|(3u<<14)))
                 | (1u<<8) | (2u<<10) | (2u<<12) | (2u<<14);
    GPIOA->OSPEEDR |= (3u<<10) | (3u<<12) | (3u<<14);
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~((0xFu<<20)|(0xFu<<24)|(0xFu<<28)))
                  | (5u<<20) | (5u<<24) | (5u<<28);
    CS_HIGH();
    /* master, software NSS, fPCLK/8, mode 0, 8-bit MSB first */
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_BR_1 | SPI_CR1_SPE;
}

static uint8_t spi_xfer(uint8_t b) {
    while (!(SPI1->SR & SPI_SR_TXE)) { }
    *(volatile uint8_t *)&SPI1->DR = b;
    while (!(SPI1->SR & SPI_SR_RXNE)) { }
    return *(volatile uint8_t *)&SPI1->DR;
}

static void spi_addr(uint8_t cmd, uint32_t a) {
    spi_xfer(cmd);
    spi_xfer((uint8_t)(a >> 16));
    spi_xfer((uint8_t)(a >> 8));
    spi_xfer((uint8_t)a);
}

static int flash_wait_ready(uint32_t timeout_ms) {
    uint32_t start = millis();
    for (;;) {
        CS_LOW(); spi_xfer(0x05); uint8_t sr = spi_xfer(0xFF); CS_HIGH();
        if (!(sr & 1)) return 0;
        if ((millis() - start) > timeout_ms) return -1;
    }
}

static void flash_wren(void) { CS_LOW(); spi_xfer(0x06); CS_HIGH(); }

int port_flash_read(uint32_t addr, uint8_t *buf, uint32_t n) {
    if (addr + n > PORT_FLASH_SIZE) return -1;
    CS_LOW();
    spi_addr(0x03, addr);
    for (uint32_t i = 0; i < n; i++) buf[i] = spi_xfer(0xFF);
    CS_HIGH();
    return 0;
}

int port_flash_erase_sector(uint32_t addr) {
    if (addr >= PORT_FLASH_SIZE) return -1;
    flash_wren();
    CS_LOW(); spi_addr(0x20, addr & ~(PORT_FLASH_SECTOR_SIZE - 1u)); CS_HIGH();
    return flash_wait_ready(500);          /* sector erase: typ 45 ms, max 400 ms */
}

int port_flash_write(uint32_t addr, const uint8_t *buf, uint32_t n) {
    if (addr + n > PORT_FLASH_SIZE) return -1;
    while (n) {
        uint32_t chunk = 256u - (addr & 255u);       /* never cross a 256-byte page */
        if (chunk > n) chunk = n;
        flash_wren();
        CS_LOW();
        spi_addr(0x02, addr);
        for (uint32_t i = 0; i < chunk; i++) spi_xfer(buf[i]);
        CS_HIGH();
        if (flash_wait_ready(10) < 0) return -1;     /* page program: max 3 ms */
        addr += chunk; buf += chunk; n -= chunk;
    }
    return 0;
}

/* ---------------- misc ---------------- */
void port_init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    SysTick->LOAD = PORT_CPU_HZ / 1000u - 1u;
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
    uart_init();
    spi_init();
}

int  port_boot_window_ms(void) { return BOOT_WINDOW_MS; }
void port_halt(int code) { (void)code; for (;;) { __asm volatile("wfi"); } }
