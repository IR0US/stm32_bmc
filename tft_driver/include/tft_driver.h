#ifndef TFT_DRIVER_H
#define TFT_DRIVER_H
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    void (*dc_set)(bool level);
    void (*cs_set)(bool level);
    void (*rst_set)(bool level);
    void (*spi_tx_8)(const uint8_t *data, uint32_t len);
    void (*spi_tx_16)(const uint16_t *data, uint32_t len);
    void (*spi_tx_lock_addr)(const uint16_t *data, uint32_t len);
    void (*LED_set)(uint8_t percent);
    void (*delay_ms)(uint32_t ms);
} tft_hal_t;

typedef struct {
    tft_hal_t hal;
    uint16_t width;
    uint16_t height;
} tft_dev_t;

void tft_init(tft_dev_t *dev, const tft_hal_t *hal, uint16_t width, uint16_t height);
void tft_send_comand(tft_dev_t *dev, uint8_t cmd);
void tft_send_data(tft_dev_t *dev, const uint8_t *data, uint32_t len);
void tft_set_window(tft_dev_t *dev, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h);
void tft_fill_widow_buf(tft_dev_t *dev, uint16_t *buf, uint32_t len);
void tft_fill_widow_color(tft_dev_t *dev, uint16_t color, uint32_t len);
#endif