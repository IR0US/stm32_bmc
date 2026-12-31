#include "tft_port.h"
#include "spi.h"
#include "tim.h"
#include "gpio.h"
#include "FreeRTOS.h"
#include "semphr.h"

tft_dev_t my_tft;
static SemaphoreHandle_t spi1_tx_done_sem = NULL;

static void stm32_dc_set(bool level) {
    HAL_GPIO_WritePin(DC_GPIO_Port, DC_Pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void stm32_cs_set(bool level) {
    HAL_GPIO_WritePin(CS_GPIO_Port, CS_Pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void stm32_rst_set(bool level) {
    HAL_GPIO_WritePin(RST_GPIO_Port, RST_Pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void stm32_spi_tx(const uint8_t *data, uint32_t len) {
    if (len == 0) return;

    bool is_inc = (READ_BIT(hspi1.hdmatx->Instance->CR, DMA_SxCR_MINC) != 0);
    uint32_t elem_size = (hspi1.Init.DataSize == SPI_DATASIZE_16BIT) ? 2 : 1;

    while (len > 0) {
        uint16_t chunk = (len > 65535) ? 65535 : (uint16_t)len;

        xSemaphoreTake(spi1_tx_done_sem, 0);
        if (HAL_SPI_Transmit_DMA(&hspi1, data, chunk) == HAL_OK) {
            if (xSemaphoreTake(spi1_tx_done_sem, pdMS_TO_TICKS(500)) != pdTRUE) {
                HAL_SPI_Abort(&hspi1);
                break;
            }
        }

        if (is_inc) {
            data += (uint32_t)chunk * elem_size;
        }
        len -= chunk;
    }
}

static void stm32_spi_set_16bit(void) {
    spi_set_16bit(&hspi1);
    
    if (hspi1.hdmatx != NULL) {
        __HAL_DMA_DISABLE(hspi1.hdmatx);
        MODIFY_REG(hspi1.hdmatx->Instance->CR, 
                   DMA_SxCR_MSIZE | DMA_SxCR_PSIZE, 
                   DMA_MDATAALIGN_HALFWORD | DMA_PDATAALIGN_HALFWORD);
    }
}

static void stm32_spi_set_8bit(void) {
    spi_set_8bit(&hspi1);
    
    if (hspi1.hdmatx != NULL) {
        __HAL_DMA_DISABLE(hspi1.hdmatx);
        MODIFY_REG(hspi1.hdmatx->Instance->CR, 
                   DMA_SxCR_MSIZE | DMA_SxCR_PSIZE, 
                   DMA_MDATAALIGN_BYTE | DMA_PDATAALIGN_BYTE);
    }
}

static void stm32_spi_tx_8(const uint8_t *data, uint32_t len) {
  stm32_spi_set_8bit();
  stm32_spi_tx((const uint8_t *)data, len);
}

static void stm32_spi_tx_16(const uint16_t *data, uint32_t len) {
    stm32_spi_set_16bit();
    stm32_spi_tx((const uint8_t *)data, len);
}

static void stm32_spi_tx_lock_addr(const uint16_t *data, uint32_t len) {
    __HAL_DMA_DISABLE(hspi1.hdmatx);
    CLEAR_BIT(hspi1.hdmatx->Instance->CR, DMA_SxCR_MINC);
    
    stm32_spi_tx_16(data, len);
    
    __HAL_DMA_DISABLE(hspi1.hdmatx);
    SET_BIT(hspi1.hdmatx->Instance->CR, DMA_SxCR_MINC);
}

static void stm32_delay_ms(uint32_t ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

static void stm_set_PWM_LED(uint8_t percent)//100% = 100
{
    static bool is_started = false;

    if(!is_started)
    {
        HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
        is_started = true;
    }
    percent = (percent > 100) ? 100 : percent;
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, 10 * percent);

}

void tft_port_init(void) {
    if (spi1_tx_done_sem == NULL) {
        spi1_tx_done_sem = xSemaphoreCreateBinary();
    }

    tft_hal_t hal = {
        .dc_set   = stm32_dc_set,
        .cs_set   = stm32_cs_set,
        .rst_set  = stm32_rst_set,
        .spi_tx_8   = stm32_spi_tx_8,
        .spi_tx_16   = stm32_spi_tx_16,
        .spi_tx_lock_addr   = stm32_spi_tx_lock_addr,
        .LED_set   = stm_set_PWM_LED,
        .delay_ms = stm32_delay_ms
    };
    stm_set_PWM_LED(0);
    tft_init(&my_tft, &hal, 320, 240);
    stm_set_PWM_LED(100);
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi->Instance == SPI1 && spi1_tx_done_sem != NULL) {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xSemaphoreGiveFromISR(spi1_tx_done_sem, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

