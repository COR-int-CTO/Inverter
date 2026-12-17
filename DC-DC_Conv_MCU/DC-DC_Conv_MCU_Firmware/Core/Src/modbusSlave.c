#include "modbusSlave.h"

#include <string.h>

enum
{
    FC01 = 1,
    FC02 = 2,
    FC03 = 3,
    FC04 = 4,
    FC05 = 5,
    FC06 = 6,
    FC0F = 15,
    FC10 = 16
};

static uint16_t U(const uint8_t *data)
{
    return (uint16_t)(((uint16_t)data[0] << 8U) | data[1]);
}

static void Ex(ModbusPort_t *p, uint8_t function, uint8_t exception)
{
    uint8_t response[3] =
    {
        (uint8_t)MODBUS_SLAVE_ID,
        (uint8_t)(function | 0x80U),
        exception
    };

    (void)Modbus_SendFrame(p, response, 3U);
}

static void ReadR(ModbusPort_t *p, uint16_t length, uint16_t *registers)
{
    uint16_t address;
    uint16_t quantity;

    if (length != 8U)
    {
        Ex(p, p->rxBuffer[1], 3U);
        return;
    }

    address = U(p->rxBuffer + 2U);
    quantity = U(p->rxBuffer + 4U);

    if (!quantity || (quantity > 125U))
    {
        Ex(p, p->rxBuffer[1], 3U);
        return;
    }

    if ((uint32_t)address + quantity > MODBUS_HOLDING_REG_COUNT)
    {
        Ex(p, p->rxBuffer[1], 2U);
        return;
    }

    uint8_t response[253];

    response[0] = MODBUS_SLAVE_ID;
    response[1] = p->rxBuffer[1];
    response[2] = (uint8_t)(quantity * 2U);

    for (uint16_t i = 0U; i < quantity; i++)
    {
        response[3U + (2U * i)] = (uint8_t)(registers[address + i] >> 8U);
        response[4U + (2U * i)] = (uint8_t)registers[address + i];
    }

    (void)Modbus_SendFrame(p, response, (uint16_t)(3U + (2U * quantity)));
}

static void ReadB(ModbusPort_t *p,
                  uint16_t length,
                  uint8_t *values,
                  uint16_t maxCount)
{
    uint16_t address;
    uint16_t quantity;

    if (length != 8U)
    {
        Ex(p, p->rxBuffer[1], 3U);
        return;
    }

    address = U(p->rxBuffer + 2U);
    quantity = U(p->rxBuffer + 4U);

    if (!quantity || (quantity > 2000U))
    {
        Ex(p, p->rxBuffer[1], 3U);
        return;
    }

    if ((uint32_t)address + quantity > maxCount)
    {
        Ex(p, p->rxBuffer[1], 2U);
        return;
    }

    uint16_t byteCount = (uint16_t)((quantity + 7U) / 8U);
    uint8_t response[28] = {0};

    response[0] = MODBUS_SLAVE_ID;
    response[1] = p->rxBuffer[1];
    response[2] = (uint8_t)byteCount;

    for (uint16_t i = 0U; i < quantity; i++)
    {
        if (values[address + i])
        {
            response[3U + (i / 8U)] |= (uint8_t)(1U << (i % 8U));
        }
    }

    (void)Modbus_SendFrame(p, response, (uint16_t)(3U + byteCount));
}

static void Write06(ModbusPort_t *p, uint16_t length)
{
    if (length != 8U)
    {
        Ex(p, FC06, 3U);
        return;
    }

    uint16_t address = U(p->rxBuffer + 2U);

    if (address >= MODBUS_HOLDING_REG_COUNT)
    {
        Ex(p, FC06, 2U);
        return;
    }

    p->holdingRegisters[address] = U(p->rxBuffer + 4U);

    (void)Modbus_SendFrame(p, p->rxBuffer, 6U);
}

static void Write10(ModbusPort_t *p, uint16_t length)
{
    if (length < 9U)
    {
        Ex(p, FC10, 3U);
        return;
    }

    uint16_t address = U(p->rxBuffer + 2U);
    uint16_t quantity = U(p->rxBuffer + 4U);
    uint8_t byteCount = p->rxBuffer[6];

    if (!quantity || (quantity > 123U) ||
        (byteCount != quantity * 2U) ||
        (length != 9U + byteCount))
    {
        Ex(p, FC10, 3U);
        return;
    }

    if ((uint32_t)address + quantity > MODBUS_HOLDING_REG_COUNT)
    {
        Ex(p, FC10, 2U);
        return;
    }

    for (uint16_t i = 0U; i < quantity; i++)
    {
        p->holdingRegisters[address + i] = U(p->rxBuffer + 7U + (2U * i));
    }

    (void)Modbus_SendFrame(p, p->rxBuffer, 6U);
}

static void Write05(ModbusPort_t *p, uint16_t length)
{
    if (length != 8U)
    {
        Ex(p, FC05, 3U);
        return;
    }

    uint16_t address = U(p->rxBuffer + 2U);
    uint16_t value = U(p->rxBuffer + 4U);

    if (address >= MODBUS_COIL_COUNT)
    {
        Ex(p, FC05, 2U);
        return;
    }

    if ((value != 0xFF00U) && (value != 0U))
    {
        Ex(p, FC05, 3U);
        return;
    }

    p->coils[address] = (value == 0xFF00U);

    (void)Modbus_SendFrame(p, p->rxBuffer, 6U);
}

static void Write0F(ModbusPort_t *p, uint16_t length)
{
    if (length < 10U)
    {
        Ex(p, FC0F, 3U);
        return;
    }

    uint16_t address = U(p->rxBuffer + 2U);
    uint16_t quantity = U(p->rxBuffer + 4U);
    uint16_t byteCount = p->rxBuffer[6];

    if (!quantity || (quantity > MODBUS_COIL_COUNT) ||
        (byteCount != (quantity + 7U) / 8U) ||
        (length != 9U + byteCount))
    {
        Ex(p, FC0F, 3U);
        return;
    }

    if ((uint32_t)address + quantity > MODBUS_COIL_COUNT)
    {
        Ex(p, FC0F, 2U);
        return;
    }

    for (uint16_t i = 0U; i < quantity; i++)
    {
        p->coils[address + i] =
            (p->rxBuffer[7U + (i / 8U)] >> (i % 8U)) & 1U;
    }

    (void)Modbus_SendFrame(p, p->rxBuffer, 6U);
}

void Modbus_HandleRequest(ModbusPort_t *p, uint16_t length)
{
    if (!p || (length < 4U))
    {
        return;
    }

    switch (p->rxBuffer[1])
    {
        case FC01:
            ReadB(p, length, p->coils, MODBUS_COIL_COUNT);
            break;

        case FC02:
            ReadB(p, length, p->discreteInputs, MODBUS_DISCRETE_COUNT);
            break;

        case FC03:
            ReadR(p, length, p->holdingRegisters);
            break;

        case FC04:
            ReadR(p, length, p->inputRegisters);
            break;

        case FC05:
            Write05(p, length);
            break;

        case FC06:
            Write06(p, length);
            break;

        case FC0F:
            Write0F(p, length);
            break;

        case FC10:
            Write10(p, length);
            break;

        default:
            Ex(p, p->rxBuffer[1], 1U);
            break;
    }
}
