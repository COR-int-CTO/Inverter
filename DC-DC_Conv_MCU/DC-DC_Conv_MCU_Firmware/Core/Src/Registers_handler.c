#include "Registers_handler.h"
#include "modbusSlave.h"

void Registers_handler(ModbusPort_t *p, uint16_t length)
{
    if (!p || (length < 4U) || (length > MODBUS_RX_BUFFER_SIZE))
    {
        return;
    }

    if (p->rxBuffer[0] != (uint8_t)MODBUS_SLAVE_ID)
    {
        return;
    }

    uint16_t receivedCrc =
        (uint16_t)p->rxBuffer[length - 2U] |
        ((uint16_t)p->rxBuffer[length - 1U] << 8U);

    if (receivedCrc != calcCRC16ModBus(p->rxBuffer, (uint16_t)(length - 2U)))
    {
        return;
    }

    Modbus_HandleRequest(p, length);
}
