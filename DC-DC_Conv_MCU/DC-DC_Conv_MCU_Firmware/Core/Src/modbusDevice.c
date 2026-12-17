#include "modbusDevice.h"
#include "Registers_handler.h"

#include <stdio.h>
#include <string.h>

static ModbusPort_t *s_port;

/**
 * @brief Переключение направления RS-485.
 *        HIGH — передача, LOW — приём.
 */
static void Dir(ModbusPort_t *p, GPIO_PinState state)
{
    if (p && p->dePort && p->dePin)
    {
        HAL_GPIO_WritePin(p->dePort, p->dePin, state);
    }
}

/**
 * @brief Вывод Modbus RTU-кадра в SWO/ITM.
 *
 * Формат: [MODBUS][RX/TX] LEN=N: AA BB CC ...
 */
static void Modbus_LogFrame(const char *direction,
                            const uint8_t *frame,
                            uint16_t length)
{
    if (!frame || length == 0U)
    {
        return;
    }

    printf("[MODBUS][%s] LEN=%u:", direction, (unsigned int)length);

    for (uint16_t i = 0U; i < length; i++)
    {
        printf(" %02X", (unsigned int)frame[i]);
    }

    printf("\r\n");
}

uint16_t calcCRC16ModBus(const uint8_t *buffer, uint16_t length)
{
    uint16_t crc = 0xFFFFU;

    if (!buffer)
    {
        return 0U;
    }

    for (uint16_t i = 0U; i < length; i++)
    {
        crc ^= buffer[i];

        for (uint8_t bit = 0U; bit < 8U; bit++)
        {
            if (crc & 1U)
            {
                crc = (uint16_t)((crc >> 1U) ^ 0xA001U);
            }
            else
            {
                crc = (uint16_t)(crc >> 1U);
            }
        }
    }

    return crc;
}

HAL_StatusTypeDef Modbus_UART_StartReceive(ModbusPort_t *p)
{
    if (!p || !p->huart)
    {
        return HAL_ERROR;
    }

    if (p->txBusy)
    {
        return HAL_BUSY;
    }

    Dir(p, GPIO_PIN_RESET);

    HAL_StatusTypeDef status =
        HAL_UARTEx_ReceiveToIdle_DMA(p->huart,
                                     p->rxBuffer,
                                     MODBUS_RX_BUFFER_SIZE);

    if ((status == HAL_OK) && p->huart->hdmarx)
    {
        __HAL_DMA_DISABLE_IT(p->huart->hdmarx, DMA_IT_HT);
    }

    return status;
}

HAL_StatusTypeDef Modbus_UART_Reset(ModbusPort_t *p)
{
    if (!p || !p->huart)
    {
        return HAL_ERROR;
    }

    (void)HAL_UART_Abort(p->huart);

    p->txBusy = 0U;

    __HAL_UART_CLEAR_OREFLAG(p->huart);
    __HAL_UART_CLEAR_FEFLAG(p->huart);
    __HAL_UART_CLEAR_NEFLAG(p->huart);
    __HAL_UART_CLEAR_PEFLAG(p->huart);

    memset(p->rxBuffer, 0, sizeof(p->rxBuffer));

    Dir(p, GPIO_PIN_RESET);

    return Modbus_UART_StartReceive(p);
}

HAL_StatusTypeDef Modbus_Init(ModbusPort_t *p,
                              UART_HandleTypeDef *uart,
                              GPIO_TypeDef *dePort,
                              uint16_t dePin)
{
    if (!p || !uart)
    {
        return HAL_ERROR;
    }

    memset(p, 0, sizeof(*p));

    p->huart = uart;
    p->dePort = dePort;
    p->dePin = dePin;
    p->initialized = 1U;

    s_port = p;

    Dir(p, GPIO_PIN_RESET);

    return Modbus_UART_StartReceive(p);
}

HAL_StatusTypeDef Modbus_SendFrame(ModbusPort_t *p,
                                   const uint8_t *frame,
                                   uint16_t length)
{
    if (!p || !p->huart || !frame || (length == 0U) ||
        ((uint32_t)length + 2U > MODBUS_TX_BUFFER_SIZE))
    {
        return HAL_ERROR;
    }

    if (p->txBusy)
    {
        return HAL_BUSY;
    }

    memcpy(p->txBuffer, frame, length);

    uint16_t crc = calcCRC16ModBus(p->txBuffer, length);

    p->txBuffer[length] = (uint8_t)crc;
    p->txBuffer[length + 1U] = (uint8_t)(crc >> 8U);

    p->txBusy = 1U;
    p->txStartedAt = HAL_GetTick();

    /* Логируем полный кадр вместе с CRC, который будет передан. */
    Modbus_LogFrame("TX", p->txBuffer, (uint16_t)(length + 2U));

    Dir(p, GPIO_PIN_SET);

    HAL_StatusTypeDef status =
        HAL_UART_Transmit_DMA(p->huart,
                              p->txBuffer,
                              (uint16_t)(length + 2U));

    if (status != HAL_OK)
    {
        p->txBusy = 0U;
        Dir(p, GPIO_PIN_RESET);
        (void)Modbus_UART_StartReceive(p);
    }

    return status;
}

void Modbus_UART_RxEventCallback(UART_HandleTypeDef *uart, uint16_t length)
{
    ModbusPort_t *p = s_port;

    if (!p || !p->initialized || (uart != p->huart))
    {
        return;
    }

    /* Сначала выводим принятые байты, затем передаём кадр обработчику. */
    if ((length > 0U) && (length <= MODBUS_RX_BUFFER_SIZE))
    {
        Modbus_LogFrame("RX", p->rxBuffer, length);
    }

    if ((length >= 4U) && (length <= MODBUS_RX_BUFFER_SIZE))
    {
        Registers_handler(p, length);
    }

    if (!p->txBusy)
    {
        (void)Modbus_UART_StartReceive(p);
    }
}

void Modbus_UART_TxCompleteCallback(UART_HandleTypeDef *uart)
{
    ModbusPort_t *p = s_port;

    if (!p || (uart != p->huart))
    {
        return;
    }

    p->txBusy = 0U;

    Dir(p, GPIO_PIN_RESET);

    (void)Modbus_UART_StartReceive(p);
}

void Modbus_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
    ModbusPort_t *p = s_port;

    if (p && (uart == p->huart))
    {
        (void)Modbus_UART_Reset(p);
    }
}

void Modbus_CheckTimeout(ModbusPort_t *p)
{
    if (p && p->initialized && p->txBusy &&
        ((HAL_GetTick() - p->txStartedAt) >= MODBUS_TX_TIMEOUT_MS))
    {
        (void)Modbus_UART_Reset(p);
    }
}
