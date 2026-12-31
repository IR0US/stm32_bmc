#include "tft_driver.h"
#include "tft_comand.h"
#include "spi.h"

#define TFT_WRITE_DATA(dev, ...) do { \
    const uint8_t d[] = { __VA_ARGS__ }; \
    tft_send_data((dev), d, sizeof(d)); \
} while (0)

#define U16_BE(val) (uint8_t)((val) >> 8), (uint8_t)((val) & 0xFF)
static uint16_t black  = 0x0000;
static uint16_t white  = 0xFFFF;

static uint8_t orientation = 0x28;

static void swap_wh(tft_dev_t *dev){
    uint16_t w = dev->width;
    dev->width = dev->height;
    dev->height = w;
}

static void set_vertical(tft_dev_t *dev)
{
    if (READ_BIT(orientation, MV)) swap_wh(dev);
    CLEAR_BIT(orientation, MV);
    SET_BIT(orientation, MX);
    CLEAR_BIT(orientation, MY);

}

static void set_horizontal(tft_dev_t *dev)
{
    if (!READ_BIT(orientation, MV)) swap_wh(dev);
    SET_BIT(orientation, MV);
    CLEAR_BIT(orientation, MX);
    CLEAR_BIT(orientation, MY);
}

static void set_vertical_mirror(tft_dev_t *dev)
{
    if (READ_BIT(orientation, MV)) swap_wh(dev);
    CLEAR_BIT(orientation, MV);
    CLEAR_BIT(orientation, MX);
    SET_BIT(orientation, MY);
}

static void set_horizontal_mirror(tft_dev_t *dev)
{
    if (!READ_BIT(orientation, MV)) swap_wh(dev);
    SET_BIT(orientation, MV);
    SET_BIT(orientation, MX);
    SET_BIT(orientation, MY);
}

const static orientation_func orientation_func_arr [] = {
    set_vertical,
    set_horizontal,
    set_vertical_mirror,
    set_horizontal_mirror
};

void set_orientation(orientation_t orient, tft_dev_t *dev)
{
    orientation_func_arr[orient](dev);
    tft_send_comand(dev, ILI9341_MADCTL);
    TFT_WRITE_DATA(dev, orientation); 
}

void tft_init(tft_dev_t *dev, const tft_hal_t *hal, uint16_t width, uint16_t height){
    dev->hal = *hal;
    dev->width = width;
    dev->height = height;
    tft_send_comand(dev, ILI9341_SWRESET);
    dev->hal.delay_ms(150);
    
    // Power set
    tft_send_comand(dev, ILI9341_PWCTRB);
    TFT_WRITE_DATA(dev, 0x00, 0xC1, 0x30);

    tft_send_comand(dev, ILI9341_POWSEQ);
    TFT_WRITE_DATA(dev, 0x64, 0x03, 0x12, 0x81);

    tft_send_comand(dev, ILI9341_DTCA);
    TFT_WRITE_DATA(dev, 0x85, 0x00, 0x78);

    tft_send_comand(dev, ILI9341_PWCTRA);
    TFT_WRITE_DATA(dev, 0x39, 0x2C, 0x00, 0x34, 0x02);

    tft_send_comand(dev, ILI9341_PRC);
    TFT_WRITE_DATA(dev, 0x20);

    tft_send_comand(dev, ILI9341_DTCB);
    TFT_WRITE_DATA(dev, 0x00, 0x00);

    tft_send_comand(dev, ILI9341_PWCTR1);
    TFT_WRITE_DATA(dev, 0x23);

    tft_send_comand(dev, ILI9341_PWCTR2);
    TFT_WRITE_DATA(dev, 0x10);

    tft_send_comand(dev, ILI9341_VMCTR1);
    TFT_WRITE_DATA(dev, 0x3E, 0x28); 

    tft_send_comand(dev, ILI9341_VMCTR2);
    TFT_WRITE_DATA(dev, 0x86); 

    // orientation
    tft_send_comand(dev, ILI9341_MADCTL);
    TFT_WRITE_DATA(dev, orientation); 

    // color format 16 bit
    tft_send_comand(dev, ILI9341_PIXFMT);
    TFT_WRITE_DATA(dev, 0x55);

    tft_send_comand(dev, ILI9341_FRMCTR1);
    TFT_WRITE_DATA(dev, 0x00, 0x18);

    tft_send_comand(dev, ILI9341_DFUNCTR);
    TFT_WRITE_DATA(dev, 0x08, 0x82, 0x27);

    // gamma curve
    tft_send_comand(dev, ILI9341_3GAMMA_EN);
    TFT_WRITE_DATA(dev, 0x00); 

    tft_send_comand(dev, ILI9341_GAMMASET);
    TFT_WRITE_DATA(dev, 0x01); 

    tft_send_comand(dev, ILI9341_GMCTRP1); 
    TFT_WRITE_DATA(dev, 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1,
                        0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00);

    tft_send_comand(dev, ILI9341_GMCTRN1); 
    TFT_WRITE_DATA(dev, 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1,
                        0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F);

    tft_send_comand(dev, ILI9341_SLPOUT);
    dev->hal.delay_ms(150);

    tft_send_comand(dev, ILI9341_DISPON);
}

void tft_send_comand(tft_dev_t *dev, uint8_t cmd){
    dev->hal.dc_set(false);
    dev->hal.cs_set(false);
    dev->hal.spi_tx_8(&cmd, 1);
    dev->hal.cs_set(true);
}

void tft_send_data(tft_dev_t *dev, const uint8_t *data, uint32_t len){
    if (len == 0) return;

    dev->hal.dc_set(true);
    dev->hal.cs_set(false);
    dev->hal.spi_tx_8(data, len);
    dev->hal.cs_set(true);
}

void tft_set_window(tft_dev_t *dev, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h){
    tft_send_comand(dev, ILI9341_CASET);
    TFT_WRITE_DATA(dev, U16_BE(x0), U16_BE((x0+w)));

    tft_send_comand(dev, ILI9341_PASET);
    TFT_WRITE_DATA(dev, U16_BE(y0), U16_BE((y0+h)));
}

void send_pixels(tft_dev_t *dev, uint16_t *buf, uint32_t len){
    tft_send_comand(dev, ILI9341_RAMWR);
    dev->hal.cs_set(false);
    dev->hal.dc_set(true);
    dev->hal.spi_tx_16(buf, len);
    dev->hal.cs_set(true);
}

void send_one_pixel(tft_dev_t *dev, uint16_t *color, uint32_t len){
    tft_send_comand(dev, ILI9341_RAMWR);
    dev->hal.cs_set(false);
    dev->hal.dc_set(true);
    dev->hal.spi_tx_lock_addr(color, len);
    dev->hal.cs_set(true);
}