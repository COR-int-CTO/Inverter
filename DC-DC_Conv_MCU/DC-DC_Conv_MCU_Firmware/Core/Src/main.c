/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "modbusDevice.h"
#include <stdio.h>
#include <stdint.h>
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
ADC_HandleTypeDef hadc2;
ADC_HandleTypeDef hadc3;
ADC_HandleTypeDef hadc4;
ADC_HandleTypeDef hadc5;
DMA_HandleTypeDef hdma_adc1;
DMA_HandleTypeDef hdma_adc2;
DMA_HandleTypeDef hdma_adc3;
DMA_HandleTypeDef hdma_adc4;
DMA_HandleTypeDef hdma_adc5;

DAC_HandleTypeDef hdac1;
DAC_HandleTypeDef hdac2;

FDCAN_HandleTypeDef hfdcan1;

HRTIM_HandleTypeDef hhrtim1;

TIM_HandleTypeDef htim15;

UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart3_rx;
DMA_HandleTypeDef hdma_usart3_tx;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};
/* Definitions for AdcMonitoringTa */
osThreadId_t AdcMonitoringTaHandle;
const osThreadAttr_t AdcMonitoringTa_attributes = {
  .name = "AdcMonitoringTa",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = 256 * 4
};
/* USER CODE BEGIN PV */
/*
 * ADC voltage conversion coefficients.
 * Assumption: VDDA = 3.3 V, 12-bit ADC (0..4095).
 * Divider factors: Vin/Vout = 501; U/2 = 247.40657.
 * Conversion runs only in the low-priority ADC_Monitor task.
 */
#define ADC_VIN_VOLTS_PER_COUNT       (0.40373626f)
#define ADC_VOUT_VOLTS_PER_COUNT      (0.40373626f)
#define ADC_U_HALF_VOLTS_PER_COUNT    (0.19937526f)

/* Updated every 10 ms by ADC_Monitor(); values are in volts. */
volatile float g_adc_vin_v = 0.0f;
volatile float g_adc_vout_v = 0.0f;
volatile float g_adc_u_half_v = 0.0f;
volatile float g_adc_vout_minus_mid_v = 0.0f;

volatile uint32_t adc1_dma_count = 0;
volatile uint32_t adc2_dma_count = 0;
volatile uint32_t adc3_dma_count = 0;
volatile uint32_t adc4_dma_count = 0;
volatile uint32_t adc5_dma_count = 0;

volatile uint16_t adc1_dma[2];
volatile uint16_t adc2_dma[2];
volatile uint16_t adc3_dma[2];
volatile uint16_t adc4_dma[2];
volatile uint16_t adc5_dma[2];
static ModbusPort_t modbusPort;

/*
 * Расчёт токов для датчиков Sinomags STK-50PL/A.
 * U25A: K1 = R56/R58 = 6,6 кОм / 10 кОм = 0,66.
 * Делитель R93/R95: K2 = 200 / (200 + 10) = 0,952381.
 * Чувствительность датчика 16 мВ/А; итоговая чувствительность 10,05714 мВ/А.
 * При VBIAS = 1,65 В ноль на входе АЦП равен 1,57143 В,
 * что соответствует коду 1950 при VDDA = 3,3 В.
 * Ноль задаётся отдельно для каждого канала и уточняется измерением RAW
 * при физически нулевом токе.
 */
#define CURRENT_ADC_VDDA_V                 (3.3f)
#define CURRENT_SENSOR_SENSITIVITY_V_A     (0.016f)
#define CURRENT_STAGE_GAIN_U25A            (0.66f)
#define CURRENT_INPUT_DIVIDER_GAIN         (200.0f / 210.0f)
#define CURRENT_TOTAL_SENSITIVITY_V_A      (CURRENT_SENSOR_SENSITIVITY_V_A * CURRENT_STAGE_GAIN_U25A * CURRENT_INPUT_DIVIDER_GAIN)
#define CURRENT_ADC_COUNTS_PER_AMP         (4095.0f * CURRENT_TOTAL_SENSITIVITY_V_A / CURRENT_ADC_VDDA_V)
#define CURRENT_ZERO_RAW_DEFAULT           (1950U)

/* Теоретический ноль; после измерения без тока откалибровать отдельно. */
/* Измеренные нули RAW при отсутствии тока: ADC1, ADC2, ADC3, ADC4. */
#define CURRENT_ZERO_ADC_IL1               (1945U)
#define CURRENT_ZERO_ADC_IL2               (1944U)
#define CURRENT_ZERO_ADC_BATTERY           (1947U)
#define CURRENT_ZERO_ADC_BUS               (1949U)

/* Рассчитанные токи, обновляются в ADC_Monitor каждые 10 мс. */
static volatile float g_current_inductor_1_a = 0.0f;
static volatile float g_current_inductor_2_a = 0.0f;
static volatile float g_current_battery_a = 0.0f;
static volatile float g_current_bus_a = 0.0f;

static float Current_RawToAmps(uint16_t raw, uint16_t zero_raw)
{
    return ((float)((int32_t)raw - (int32_t)zero_raw)) /
           CURRENT_ADC_COUNTS_PER_AMP;
}

static int32_t Current_AmpsToCentiAmps(float current_a)
{
    float scaled = current_a * 100.0f;
    return (int32_t)((scaled >= 0.0f) ? (scaled + 0.5f) : (scaled - 0.5f));
}

/* Знаковое значение в Input Register: 0,01 А/бит, дополнительный код. */
static uint16_t Current_AmpsToModbus(float current_a)
{
    int32_t centi_amps = Current_AmpsToCentiAmps(current_a);

    if (centi_amps > 32767)
        centi_amps = 32767;
    else if (centi_amps < -32768)
        centi_amps = -32768;

    return (uint16_t)((int16_t)centi_amps);
}

/*
 * Расчёт мощностей DC-DC преобразователя.
 * VIN/IIN относятся к батарейной стороне, VOUT/IOUT — к стороне DC-шины.
 * Принятое направление: разряд — обе мощности положительные,
 * заряд — обе мощности отрицательные.
 * Мощности передаются как знаковый int32_t в ваттах:
 * младшее слово — регистр 11/13, старшее — регистр 12/14.
 * КПД передаётся в сотых долях процента: 9856 = 98,56 %.
 */
#define POWER_EFFICIENCY_MIN_INPUT_W       (100.0f)

static int32_t Power_WToInt32(float power_w)
{
    if (power_w >= 2147483520.0f)
        return INT32_MAX;
    if (power_w <= -2147483648.0f)
        return INT32_MIN;

    return (int32_t)((power_w >= 0.0f) ?
                     (power_w + 0.5f) : (power_w - 0.5f));
}

static void Modbus_WriteInt32Registers(uint16_t low_index,
                                       uint16_t high_index,
                                       int32_t value)
{
    uint32_t raw = (uint32_t)value;

    modbusPort.inputRegisters[low_index] = (uint16_t)(raw & 0xFFFFU);
    modbusPort.inputRegisters[high_index] = (uint16_t)(raw >> 16);
}

static void Modbus_UpdatePowerRegisters(void)
{
    float battery_power_w = g_adc_vin_v * g_current_battery_a;
    float bus_power_w = g_adc_vout_v * g_current_bus_a;
    float efficiency_percent_x100 = 0.0f;
    float input_power_abs_w = fabsf(battery_power_w);
    float output_power_abs_w = fabsf(bus_power_w);

    /* Сохраняем направление потока энергии в знаке обеих мощностей. */
    Modbus_WriteInt32Registers(MODBUS_INPUT_REG_PWR_IN_LOW,MODBUS_INPUT_REG_PWR_IN_HIGH,Power_WToInt32(battery_power_w));
    Modbus_WriteInt32Registers(MODBUS_INPUT_REG_PWR_OUT_LOW,MODBUS_INPUT_REG_PWR_OUT_HIGH,Power_WToInt32(bus_power_w));

    /*
     * КПД рассчитывается только при достаточной входной мощности
     * и согласованном направлении потока на обеих сторонах.
     * При малой мощности или переходном рассогласовании записываем 0.
     */
    if ((input_power_abs_w >= POWER_EFFICIENCY_MIN_INPUT_W) &&
        ((battery_power_w >= 0.0f && bus_power_w >= 0.0f) ||
         (battery_power_w < 0.0f && bus_power_w < 0.0f)))
    {
        efficiency_percent_x100 = (output_power_abs_w / input_power_abs_w) * 10000.0f;

        if (efficiency_percent_x100 > 65535.0f)
            efficiency_percent_x100 = 65535.0f;
    }

    modbusPort.inputRegisters[MODBUS_INPUT_REG_EFFICIENCY] =
        (uint16_t)(efficiency_percent_x100 + 0.5f);
}

static void Modbus_UpdateCurrentRegisters(void)
{
    /* Регистры 04/05 — батарея/шина, 06/07 — дроссели 1/2. */
    modbusPort.inputRegisters[MODBUS_INPUT_REG_IIN] =
        Current_AmpsToModbus(g_current_battery_a);
    modbusPort.inputRegisters[MODBUS_INPUT_REG_IOUT] =
        Current_AmpsToModbus(g_current_bus_a);
    modbusPort.inputRegisters[MODBUS_INPUT_REG_IL1] =
        Current_AmpsToModbus(g_current_inductor_1_a);
    modbusPort.inputRegisters[MODBUS_INPUT_REG_IL2] =
        Current_AmpsToModbus(g_current_inductor_2_a);
}

static void Current_PrintValue(const char *name, float current_a)
{
    int32_t centi_amps = Current_AmpsToCentiAmps(current_a);
    uint32_t magnitude = (uint32_t)((centi_amps < 0) ? -centi_amps : centi_amps);

    printf("%s=%s%lu.%02lu A",
           name,
           (centi_amps < 0) ? "-" : "",
           (unsigned long)(magnitude / 100U),
           (unsigned long)(magnitude % 100U));
}

/* Копирование актуальных ADC DMA RAW в Input Registers 30-39 (FC04). */
static void Modbus_UpdateAdcRawRegisters(void)
{
    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC1_RANK1] = adc1_dma[0];
    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC1_RANK2] = adc1_dma[1];

    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC2_RANK1] = adc2_dma[0];
    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC2_RANK2] = adc2_dma[1];

    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC3_RANK1] = adc3_dma[0];
    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC3_RANK2] = adc3_dma[1];

    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC4_RANK1] = adc4_dma[0];
    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC4_RANK2] = adc4_dma[1];

    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC5_RANK1] = adc5_dma[0];
    modbusPort.inputRegisters[MODBUS_INPUT_REG_ADC5_RANK2] = adc5_dma[1];
}

/*
 * Publish measured voltages to Input Registers 01-03.
 * Register format is 0.1 V per bit (e.g. 800.0 V -> 8000).
 * Register 03 contains the measured half-bus / midpoint voltage U/2.
 */
static uint16_t Modbus_VoltageToRegister(float voltage_v)
{
    float scaled;

    if (voltage_v <= 0.0f)
    {
        return 0U;
    }

    scaled = voltage_v * 10.0f;

    if (scaled >= 65535.0f)
    {
        return 65535U;
    }

    return (uint16_t)(scaled + 0.5f);
}

static void Modbus_UpdateVoltageRegisters(void)
{
    modbusPort.inputRegisters[MODBUS_INPUT_REG_VIN] =
        Modbus_VoltageToRegister(g_adc_vin_v);

    modbusPort.inputRegisters[MODBUS_INPUT_REG_VOUT] =
        Modbus_VoltageToRegister(g_adc_vout_v);

    modbusPort.inputRegisters[MODBUS_INPUT_REG_VMID] =
        Modbus_VoltageToRegister(g_adc_u_half_v);
}


/*
 * Измерение температуры термисторами NTC 10 кОм, Beta = 3950.
 * Схема: +3,3 В — резистор 10 кОм — вход АЦП — NTC — GND.
 * Разрешение АЦП — 12 бит (0...4095).
 * Регистры Modbus 08/09 содержат знаковую температуру с шагом 0,1 °C.
 */
#define NTC_PULLUP_OHM             (10000.0f)
#define NTC_R25_OHM                (10000.0f)
#define NTC_BETA                   (3950.0f)
#define NTC_T25_K                  (298.15f)
#define NTC_ADC_MAX                (4095U)
#define NTC_FILTER_ALPHA           (0.20f)
#define NTC_UPDATE_DIVIDER         (10U)  /* ADC_Monitor: 10 мс × 10 = 100 мс */

static uint8_t NTC_RawToCelsius(uint16_t raw, float *temperature_c)
{
    float resistance_ohm;
    float inverse_temperature;
    float temperature;

    if ((temperature_c == NULL) || (raw == 0U) || (raw >= NTC_ADC_MAX))
    {
        return 0U;
    }

    /* Для схемы: +3,3 В — подтяжка 10 кОм — вход АЦП — NTC — GND. */
    resistance_ohm = NTC_PULLUP_OHM *
                     ((float)raw / (float)(NTC_ADC_MAX - raw));

    if (resistance_ohm <= 0.0f)
    {
        return 0U;
    }

    inverse_temperature =
        (1.0f / NTC_T25_K) +
        (logf(resistance_ohm / NTC_R25_OHM) / NTC_BETA);

    if (inverse_temperature <= 0.0f)
    {
        return 0U;
    }

    temperature = (1.0f / inverse_temperature) - 273.15f;

    /* Отбрасываем обрыв, короткое замыкание и неправдоподобные значения. */
    if ((temperature < -100.0f) || (temperature > 200.0f))
    {
        return 0U;
    }

    *temperature_c = temperature;
    return 1U;
}

static void NTC_UpdateModbusRegisters(uint16_t raw_ntc1, uint16_t raw_ntc2)
{
    static float filtered_ntc1_c = 0.0f;
    static float filtered_ntc2_c = 0.0f;
    static uint8_t ntc1_initialized = 0U;
    static uint8_t ntc2_initialized = 0U;
    float measured_c;
    int16_t temperature_x10;

    if (NTC_RawToCelsius(raw_ntc1, &measured_c) != 0U)
    {
        if (ntc1_initialized == 0U)
        {
            filtered_ntc1_c = measured_c;
            ntc1_initialized = 1U;
        }
        else
        {
            filtered_ntc1_c += NTC_FILTER_ALPHA *
                               (measured_c - filtered_ntc1_c);
        }

        temperature_x10 = (int16_t)(
            (filtered_ntc1_c >= 0.0f) ?
            (filtered_ntc1_c * 10.0f + 0.5f) :
            (filtered_ntc1_c * 10.0f - 0.5f));

        modbusPort.inputRegisters[MODBUS_INPUT_REG_TEMPERATURE_1] =
            (uint16_t)temperature_x10;
    }

    if (NTC_RawToCelsius(raw_ntc2, &measured_c) != 0U)
    {
        if (ntc2_initialized == 0U)
        {
            filtered_ntc2_c = measured_c;
            ntc2_initialized = 1U;
        }
        else
        {
            filtered_ntc2_c += NTC_FILTER_ALPHA *
                               (measured_c - filtered_ntc2_c);
        }

        temperature_x10 = (int16_t)(
            (filtered_ntc2_c >= 0.0f) ?
            (filtered_ntc2_c * 10.0f + 0.5f) :
            (filtered_ntc2_c * 10.0f - 0.5f));

        modbusPort.inputRegisters[MODBUS_INPUT_REG_TEMPERATURE_2] =
            (uint16_t)temperature_x10;
    }
}

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_HRTIM1_Init(void);
static void MX_ADC1_Init(void);
static void MX_ADC2_Init(void);
static void MX_ADC3_Init(void);
static void MX_ADC4_Init(void);
static void MX_ADC5_Init(void);
static void MX_DAC1_Init(void);
static void MX_DAC2_Init(void);
static void MX_FDCAN1_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_TIM15_Init(void);
void StartDefaultTask(void *argument);
void ADC_Monitor(void *argument);

/* USER CODE BEGIN PFP */
static void HRTIM_ADC_CMP3_Init(void);
static void HRTIM_ADC_Trigger_Init(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


/* DAC2 OUT1 test: ramp 0->4095 in 2 s, hold 2 s, ramp down in 2 s. */
#define DAC_TEST_MAX       2900U
#define DAC_TEST_RAMP_MS   2000U
#define DAC_TEST_HOLD_MS   12000U
#define DAC_TEST_PERIOD_MS (2U * DAC_TEST_RAMP_MS + DAC_TEST_HOLD_MS)

static void DAC2_OUT1_Update(uint32_t elapsed_ms)
{
    uint32_t phase = elapsed_ms % DAC_TEST_PERIOD_MS;
    uint32_t value;
    if (phase < DAC_TEST_RAMP_MS)
    {
        value = (phase * DAC_TEST_MAX) / DAC_TEST_RAMP_MS;
    }
    else if (phase < (DAC_TEST_RAMP_MS + DAC_TEST_HOLD_MS))
    {
        value = DAC_TEST_MAX;
    }
    else
    {
        uint32_t down_time = phase - DAC_TEST_RAMP_MS - DAC_TEST_HOLD_MS;
        value = DAC_TEST_MAX -
                (down_time * DAC_TEST_MAX) / DAC_TEST_RAMP_MS;
    }

    (void)HAL_DAC_SetValue(&hdac2, DAC_CHANNEL_1,
                           DAC_ALIGN_12B_R, value);
}


#ifdef __GNUC__

int _write(int file, char *ptr, int len)
{
    (void)file;

    for (int i = 0; i < len; i++)
    {
        ITM_SendChar((uint32_t)ptr[i]);
    }

    return len;
}

#else

int fputc(int ch, FILE *f)
{
    (void)f;

    ITM_SendChar((uint32_t)ch);

    return ch;
}

#endif
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_HRTIM1_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_ADC3_Init();
  MX_ADC4_Init();
  MX_ADC5_Init();
  MX_DAC1_Init();
  MX_DAC2_Init();
  MX_FDCAN1_Init();
  MX_USART3_UART_Init();
  MX_TIM15_Init();
  /* USER CODE BEGIN 2 */
  /* USART3 IDLE IRQ for Modbus ReceiveToIdle DMA; kept outside CubeMX files. */
  HAL_NVIC_SetPriority(USART3_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(USART3_IRQn);

  LED_1_ON;
  LED_2_ON;
  LED_3_ON;
  LED_4_ON;
  LED_5_ON;
  LED_6_ON;

  /* Modbus RTU Slave: USART3, RS-485 DE = PD10 (DIRECT). */
  if (Modbus_Init(&modbusPort, &huart3, GPIOD, GPIO_PIN_10) != HAL_OK) Error_Handler();

  /* ============================================================ * 1. ADC calibration * ============================================================ */
  printf("ADC calibration...\r\n");
  if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK)
  { printf("ERROR: ADC1 calibration\r\n");
  Error_Handler(); }
  if (HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED) != HAL_OK)
  { printf("ERROR: ADC2 calibration\r\n");
  Error_Handler(); }
  if (HAL_ADCEx_Calibration_Start(&hadc3, ADC_SINGLE_ENDED) != HAL_OK) {
	  printf("ERROR: ADC3 calibration\r\n");
	  Error_Handler(); }
  if (HAL_ADCEx_Calibration_Start(&hadc4, ADC_SINGLE_ENDED) != HAL_OK) {
	  printf("ERROR: ADC4 calibration\r\n");
	  Error_Handler(); }
  if (HAL_ADCEx_Calibration_Start(&hadc5, ADC_SINGLE_ENDED) != HAL_OK) {
	  printf("ERROR: ADC5 calibration\r\n");
	  Error_Handler(); }
      printf("ADC calibration OK\r\n");
	  /* ============================================================ *
	   * 2. Configure HRTIM ADC compare event *
	   * * CMP3 = point where ADC conversion will be triggered *
	   * ============================================================ */
	  printf("HRTIM ADC CMP3 init...\r\n"); HRTIM_ADC_CMP3_Init();
	  printf("HRTIM ADC CMP3 OK\r\n");
	  /* ============================================================
	   * * 3. Configure HRTIM ADC trigger *
	   * * Timer A CMP3 -> ADC Trigger 1
	   * * ============================================================ */
	  printf("HRTIM ADC Trigger init...\r\n");
	  HRTIM_ADC_Trigger_Init();
	  printf("HRTIM ADC Trigger OK\r\n");
	  /* ============================================================
	   * * 4. Start ADCs * * IMPORTANT: * ADCs are armed BEFORE HRTIM counter starts.
	   *  * Therefore the first HRTIM TRG1 event can immediately * start an ADC conversion.
	   *  * ============================================================ */
	  /*
	      printf("Starting ADCs...\r\n");
	  if (HAL_ADC_Start_IT(&hadc1) != HAL_OK) {
		  printf("ERROR: ADC1 Start_IT\r\n");
		  Error_Handler(); }
	  if (HAL_ADC_Start_IT(&hadc2) != HAL_OK) {
		  printf("ERROR: ADC2 Start_IT\r\n");
		  Error_Handler(); }
	  if (HAL_ADC_Start_IT(&hadc3) != HAL_OK) {
		  printf("ERROR: ADC3 Start_IT\r\n");
		  Error_Handler(); }
	  if (HAL_ADC_Start_IT(&hadc4) != HAL_OK) {
		  printf("ERROR: ADC4 Start\r\n");
		  Error_Handler(); }
	  if (HAL_ADC_Start_IT(&hadc5) != HAL_OK) {
		  printf("ERROR: ADC5 Start\r\n");
		  Error_Handler(); }
	      printf("ADCs started\r\n");
	      */
	  /* ============================================================ * 5. Diagnostics * ============================================================ */
	  printf("\r\n"); printf("========================================\r\n");
	  printf("STM32G474 START\r\n"); printf("========================================\r\n");
	  printf("SystemCoreClock = %lu Hz\r\n", SystemCoreClock);
	  printf("HCLK = %lu Hz\r\n", HAL_RCC_GetHCLKFreq());
	  printf("PCLK1 = %lu Hz\r\n", HAL_RCC_GetPCLK1Freq());
	  printf("PCLK2 = %lu Hz\r\n", HAL_RCC_GetPCLK2Freq());
	  printf("HRTIM init OK\r\n");
	  /* ============================================================
	   * * 6. Enable HRTIM outputs * * Counters are still stopped at this point.
	   * * ============================================================ */
	  if (HAL_HRTIM_WaveformOutputStart( &hhrtim1, HRTIM_OUTPUT_TA1 |
			  HRTIM_OUTPUT_TA2 | HRTIM_OUTPUT_TB1 | HRTIM_OUTPUT_TB2 |
			  HRTIM_OUTPUT_TC1 | HRTIM_OUTPUT_TC2 | HRTIM_OUTPUT_TD1 |
			  HRTIM_OUTPUT_TD2) != HAL_OK) {
		  printf("ERROR: WaveformOutputStart\r\n"); Error_Handler(); }
	  printf("HRTIM outputs enabled\r\n");

	  printf("Starting ADC DMA...\r\n");

	  if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc1_dma, 2) != HAL_OK)
	  {
	      printf("ERROR ADC1 Start_DMA, error=0x%08lX\r\n",
	             HAL_ADC_GetError(&hadc1));
	      Error_Handler();
	  }
	  printf("ADC1 DMA started\r\n");

	  if (HAL_ADC_Start_DMA(&hadc2, (uint32_t *)adc2_dma, 2) != HAL_OK)
	  {
	      printf("ERROR ADC2 Start_DMA, error=0x%08lX\r\n",
	             HAL_ADC_GetError(&hadc2));
	      Error_Handler();
	  }
	  printf("ADC2 DMA started\r\n");

	  if (HAL_ADC_Start_DMA(&hadc3, (uint32_t *)adc3_dma, 2) != HAL_OK)
	  {
	      printf("ERROR ADC3 Start_DMA, error=0x%08lX\r\n",
	             HAL_ADC_GetError(&hadc3));
	      Error_Handler();
	  }
	  printf("ADC3 DMA started\r\n");

	  if (HAL_ADC_Start_DMA(&hadc4, (uint32_t *)adc4_dma, 2) != HAL_OK)
	  {
	      printf("ERROR ADC4 Start_DMA, error=0x%08lX\r\n",
	             HAL_ADC_GetError(&hadc4));
	      Error_Handler();
	  }
	  printf("ADC4 DMA started\r\n");

	  if (HAL_ADC_Start_DMA(&hadc5, (uint32_t *)adc5_dma, 2) != HAL_OK)
	  {
	      printf("ERROR ADC5 Start_DMA, error=0x%08lX\r\n",
	             HAL_ADC_GetError(&hadc5));
	      Error_Handler();
	  }
	  printf("ADC5 DMA started\r\n");

	  /* ============================================================
	   * * 7. Start HRTIM counters * * THIS is what actually starts generating CMP3 events.
	   *  * ADCs are already armed at this point.
	   *   * ============================================================ */
	  if (HAL_HRTIM_WaveformCounterStart( &hhrtim1, HRTIM_TIMERID_TIMER_A | HRTIM_TIMERID_TIMER_B | HRTIM_TIMERID_TIMER_C | HRTIM_TIMERID_TIMER_D) != HAL_OK) {
		  printf("ERROR: WaveformCounterStart\r\n"); Error_Handler(); }
	  printf("HRTIM Timer A + B + C + D started\r\n");
	  /* ============================================================ * 8. HRTIM diagnostics * ============================================================ */
	  printf("OENR = 0x%08lX\r\n", (unsigned long)HRTIM1->sCommonRegs.OENR);
	  printf("TIMA PER = 0x%04lX\r\n", (unsigned long)HRTIM1->sTimerxRegs[0].PERxR);
	  printf("TIMA CMP1 = 0x%04lX\r\n", (unsigned long)HRTIM1->sTimerxRegs[0].CMP1xR);
	  printf("TIMA CNT = 0x%04lX\r\n", (unsigned long)HRTIM1->sTimerxRegs[0].CNTxR); HAL_Delay(10);
	  printf("TIMA CNT+10ms = 0x%04lX\r\n", (unsigned long)HRTIM1->sTimerxRegs[0].CNTxR);
	  printf("========================================\r\n");

	        /* DAC2 OUT1 is controlled by the PB8 button in StartDefaultTask().
       * Keep the output at zero until the button is pressed. */
      (void)HAL_DAC_SetValue(&hdac2, DAC_CHANNEL_1,
                             DAC_ALIGN_12B_R, 0U);

    LED_1_OFF;
    LED_2_OFF;
    LED_3_OFF;
    LED_4_OFF;
    LED_5_OFF;
    LED_6_OFF;

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of AdcMonitoringTa */
  AdcMonitoringTaHandle = osThreadNew(ADC_Monitor, NULL, &AdcMonitoringTa_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.GainCompensation = 0;
  hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 2;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief ADC2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC2_Init(void)
{

  /* USER CODE BEGIN ADC2_Init 0 */

  /* USER CODE END ADC2_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC2_Init 1 */

  /* USER CODE END ADC2_Init 1 */

  /** Common config
  */
  hadc2.Instance = ADC2;
  hadc2.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc2.Init.Resolution = ADC_RESOLUTION_12B;
  hadc2.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc2.Init.GainCompensation = 0;
  hadc2.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc2.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  hadc2.Init.LowPowerAutoWait = DISABLE;
  hadc2.Init.ContinuousConvMode = DISABLE;
  hadc2.Init.NbrOfConversion = 2;
  hadc2.Init.DiscontinuousConvMode = DISABLE;
  hadc2.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc2.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc2.Init.DMAContinuousRequests = ENABLE;
  hadc2.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc2.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc2, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_5;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  if (HAL_ADC_ConfigChannel(&hadc2, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC2_Init 2 */

  /* USER CODE END ADC2_Init 2 */

}

/**
  * @brief ADC3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC3_Init(void)
{

  /* USER CODE BEGIN ADC3_Init 0 */

  /* USER CODE END ADC3_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC3_Init 1 */

  /* USER CODE END ADC3_Init 1 */

  /** Common config
  */
  hadc3.Instance = ADC3;
  hadc3.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc3.Init.Resolution = ADC_RESOLUTION_12B;
  hadc3.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc3.Init.GainCompensation = 0;
  hadc3.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc3.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  hadc3.Init.LowPowerAutoWait = DISABLE;
  hadc3.Init.ContinuousConvMode = DISABLE;
  hadc3.Init.NbrOfConversion = 2;
  hadc3.Init.DiscontinuousConvMode = DISABLE;
  hadc3.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc3.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc3.Init.DMAContinuousRequests = ENABLE;
  hadc3.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc3.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc3) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc3, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_3;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC3_Init 2 */

  /* USER CODE END ADC3_Init 2 */

}

/**
  * @brief ADC4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC4_Init(void)
{

  /* USER CODE BEGIN ADC4_Init 0 */

  /* USER CODE END ADC4_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC4_Init 1 */

  /* USER CODE END ADC4_Init 1 */

  /** Common config
  */
  hadc4.Instance = ADC4;
  hadc4.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc4.Init.Resolution = ADC_RESOLUTION_12B;
  hadc4.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc4.Init.GainCompensation = 0;
  hadc4.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc4.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  hadc4.Init.LowPowerAutoWait = DISABLE;
  hadc4.Init.ContinuousConvMode = DISABLE;
  hadc4.Init.NbrOfConversion = 2;
  hadc4.Init.DiscontinuousConvMode = DISABLE;
  hadc4.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc4.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc4.Init.DMAContinuousRequests = ENABLE;
  hadc4.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc4.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc4) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc4, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  if (HAL_ADC_ConfigChannel(&hadc4, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC4_Init 2 */

  /* USER CODE END ADC4_Init 2 */

}

/**
  * @brief ADC5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC5_Init(void)
{

  /* USER CODE BEGIN ADC5_Init 0 */

  /* USER CODE END ADC5_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC5_Init 1 */

  /* USER CODE END ADC5_Init 1 */

  /** Common config
  */
  hadc5.Instance = ADC5;
  hadc5.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc5.Init.Resolution = ADC_RESOLUTION_12B;
  hadc5.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc5.Init.GainCompensation = 0;
  hadc5.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc5.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  hadc5.Init.LowPowerAutoWait = DISABLE;
  hadc5.Init.ContinuousConvMode = DISABLE;
  hadc5.Init.NbrOfConversion = 2;
  hadc5.Init.DiscontinuousConvMode = DISABLE;
  hadc5.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc5.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc5.Init.DMAContinuousRequests = ENABLE;
  hadc5.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc5.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc5) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_10;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc5, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_11;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  if (HAL_ADC_ConfigChannel(&hadc5, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC5_Init 2 */

  /* USER CODE END ADC5_Init 2 */

}

/**
  * @brief DAC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_DAC1_Init(void)
{

  /* USER CODE BEGIN DAC1_Init 0 */

  /* USER CODE END DAC1_Init 0 */

  DAC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN DAC1_Init 1 */

  /* USER CODE END DAC1_Init 1 */

  /** DAC Initialization
  */
  hdac1.Instance = DAC1;
  if (HAL_DAC_Init(&hdac1) != HAL_OK)
  {
    Error_Handler();
  }

  /** DAC channel OUT1 config
  */
  sConfig.DAC_HighFrequency = DAC_HIGH_FREQUENCY_INTERFACE_MODE_AUTOMATIC;
  sConfig.DAC_DMADoubleDataMode = DISABLE;
  sConfig.DAC_SignedFormat = DISABLE;
  sConfig.DAC_SampleAndHold = DAC_SAMPLEANDHOLD_DISABLE;
  sConfig.DAC_Trigger = DAC_TRIGGER_NONE;
  sConfig.DAC_Trigger2 = DAC_TRIGGER_NONE;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
  sConfig.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_EXTERNAL;
  sConfig.DAC_UserTrimming = DAC_TRIMMING_FACTORY;
  if (HAL_DAC_ConfigChannel(&hdac1, &sConfig, DAC_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }

  /** DAC channel OUT2 config
  */
  if (HAL_DAC_ConfigChannel(&hdac1, &sConfig, DAC_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DAC1_Init 2 */

  /* USER CODE END DAC1_Init 2 */

}

/**
  * @brief DAC2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_DAC2_Init(void)
{

  /* USER CODE BEGIN DAC2_Init 0 */

  /* USER CODE END DAC2_Init 0 */

  DAC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN DAC2_Init 1 */

  /* USER CODE END DAC2_Init 1 */

  /** DAC Initialization
  */
  hdac2.Instance = DAC2;
  if (HAL_DAC_Init(&hdac2) != HAL_OK)
  {
    Error_Handler();
  }

  /** DAC channel OUT1 config
  */
  sConfig.DAC_HighFrequency = DAC_HIGH_FREQUENCY_INTERFACE_MODE_AUTOMATIC;
  sConfig.DAC_DMADoubleDataMode = DISABLE;
  sConfig.DAC_SignedFormat = DISABLE;
  sConfig.DAC_SampleAndHold = DAC_SAMPLEANDHOLD_DISABLE;
  sConfig.DAC_Trigger = DAC_TRIGGER_NONE;
  sConfig.DAC_Trigger2 = DAC_TRIGGER_NONE;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
  sConfig.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_EXTERNAL;
  sConfig.DAC_UserTrimming = DAC_TRIMMING_FACTORY;
  if (HAL_DAC_ConfigChannel(&hdac2, &sConfig, DAC_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DAC2_Init 2 */

  /* USER CODE END DAC2_Init 2 */
}

/**
  * @brief FDCAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_FDCAN1_Init(void)
{

  /* USER CODE BEGIN FDCAN1_Init 0 */

  /* USER CODE END FDCAN1_Init 0 */

  /* USER CODE BEGIN FDCAN1_Init 1 */

  /* USER CODE END FDCAN1_Init 1 */
  hfdcan1.Instance = FDCAN1;
  hfdcan1.Init.ClockDivider = FDCAN_CLOCK_DIV1;
  hfdcan1.Init.FrameFormat = FDCAN_FRAME_CLASSIC;
  hfdcan1.Init.Mode = FDCAN_MODE_NORMAL;
  hfdcan1.Init.AutoRetransmission = DISABLE;
  hfdcan1.Init.TransmitPause = DISABLE;
  hfdcan1.Init.ProtocolException = DISABLE;
  hfdcan1.Init.NominalPrescaler = 16;
  hfdcan1.Init.NominalSyncJumpWidth = 1;
  hfdcan1.Init.NominalTimeSeg1 = 1;
  hfdcan1.Init.NominalTimeSeg2 = 1;
  hfdcan1.Init.DataPrescaler = 1;
  hfdcan1.Init.DataSyncJumpWidth = 1;
  hfdcan1.Init.DataTimeSeg1 = 1;
  hfdcan1.Init.DataTimeSeg2 = 1;
  hfdcan1.Init.StdFiltersNbr = 0;
  hfdcan1.Init.ExtFiltersNbr = 0;
  hfdcan1.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;
  if (HAL_FDCAN_Init(&hfdcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN FDCAN1_Init 2 */

  /* USER CODE END FDCAN1_Init 2 */

}

/**
  * @brief HRTIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_HRTIM1_Init(void)
{

  /* USER CODE BEGIN HRTIM1_Init 0 */

  /* USER CODE END HRTIM1_Init 0 */

  HRTIM_ADCTriggerCfgTypeDef pADCTriggerCfg = {0};
  HRTIM_TimeBaseCfgTypeDef pTimeBaseCfg = {0};
  HRTIM_TimerCfgTypeDef pTimerCfg = {0};
  HRTIM_TimerCtlTypeDef pTimerCtl = {0};
  HRTIM_CompareCfgTypeDef pCompareCfg = {0};
  HRTIM_DeadTimeCfgTypeDef pDeadTimeCfg = {0};
  HRTIM_OutputCfgTypeDef pOutputCfg = {0};

  /* USER CODE BEGIN HRTIM1_Init 1 */

  /* USER CODE END HRTIM1_Init 1 */
  hhrtim1.Instance = HRTIM1;
  hhrtim1.Init.HRTIMInterruptResquests = HRTIM_IT_NONE;
  hhrtim1.Init.SyncOptions = HRTIM_SYNCOPTION_MASTER;
  hhrtim1.Init.SyncOutputSource = HRTIM_SYNCOUTPUTSOURCE_MASTER_START;
  hhrtim1.Init.SyncOutputPolarity = HRTIM_SYNCOUTPUTPOLARITY_NONE;
  if (HAL_HRTIM_Init(&hhrtim1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_DLLCalibrationStart(&hhrtim1, HRTIM_CALIBRATIONRATE_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_PollForDLLCalibration(&hhrtim1, 10) != HAL_OK)
  {
    Error_Handler();
  }
  pADCTriggerCfg.UpdateSource = HRTIM_ADCTRIGGERUPDATE_MASTER;
  pADCTriggerCfg.Trigger = HRTIM_ADCTRIGGEREVENT13_TIMERA_RESET;
  if (HAL_HRTIM_ADCTriggerConfig(&hhrtim1, HRTIM_ADCTRIGGER_1, &pADCTriggerCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_ADCPostScalerConfig(&hhrtim1, HRTIM_ADCTRIGGER_1, 0x0) != HAL_OK)
  {
    Error_Handler();
  }
  pTimeBaseCfg.Period = 0xFFDF;
  pTimeBaseCfg.RepetitionCounter = 0x00;
  pTimeBaseCfg.PrescalerRatio = HRTIM_PRESCALERRATIO_MUL32;
  pTimeBaseCfg.Mode = HRTIM_MODE_CONTINUOUS;
  if (HAL_HRTIM_TimeBaseConfig(&hhrtim1, HRTIM_TIMERINDEX_MASTER, &pTimeBaseCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pTimerCfg.InterruptRequests = HRTIM_MASTER_IT_NONE;
  pTimerCfg.DMARequests = HRTIM_MASTER_DMA_NONE;
  pTimerCfg.DMASrcAddress = 0x0000;
  pTimerCfg.DMADstAddress = 0x0000;
  pTimerCfg.DMASize = 0x1;
  pTimerCfg.HalfModeEnable = HRTIM_HALFMODE_DISABLED;
  pTimerCfg.InterleavedMode = HRTIM_INTERLEAVED_MODE_DISABLED;
  pTimerCfg.StartOnSync = HRTIM_SYNCSTART_DISABLED;
  pTimerCfg.ResetOnSync = HRTIM_SYNCRESET_DISABLED;
  pTimerCfg.DACSynchro = HRTIM_DACSYNC_NONE;
  pTimerCfg.PreloadEnable = HRTIM_PRELOAD_DISABLED;
  pTimerCfg.UpdateGating = HRTIM_UPDATEGATING_INDEPENDENT;
  pTimerCfg.BurstMode = HRTIM_TIMERBURSTMODE_MAINTAINCLOCK;
  pTimerCfg.RepetitionUpdate = HRTIM_UPDATEONREPETITION_DISABLED;
  pTimerCfg.ReSyncUpdate = HRTIM_TIMERESYNC_UPDATE_UNCONDITIONAL;
  if (HAL_HRTIM_WaveformTimerConfig(&hhrtim1, HRTIM_TIMERINDEX_MASTER, &pTimerCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pTimeBaseCfg.Period = 0xA36;
  pTimeBaseCfg.PrescalerRatio = HRTIM_PRESCALERRATIO_MUL2;
  if (HAL_HRTIM_TimeBaseConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, &pTimeBaseCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pTimerCtl.UpDownMode = HRTIM_TIMERUPDOWNMODE_UPDOWN;
  pTimerCtl.TrigHalf = HRTIM_TIMERTRIGHALF_DISABLED;
  pTimerCtl.GreaterCMP3 = HRTIM_TIMERGTCMP3_EQUAL;
  pTimerCtl.GreaterCMP1 = HRTIM_TIMERGTCMP1_EQUAL;
  pTimerCtl.DualChannelDacEnable = HRTIM_TIMER_DCDE_DISABLED;
  if (HAL_HRTIM_WaveformTimerControl(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, &pTimerCtl) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_RollOverModeConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, HRTIM_TIM_FEROM_BOTH|HRTIM_TIM_BMROM_BOTH
                              |HRTIM_TIM_ADROM_BOTH|HRTIM_TIM_OUTROM_BOTH
                              |HRTIM_TIM_ROM_BOTH) != HAL_OK)
  {
    Error_Handler();
  }
  pTimerCfg.InterruptRequests = HRTIM_TIM_IT_NONE;
  pTimerCfg.DMARequests = HRTIM_TIM_DMA_NONE;
  pTimerCfg.PushPull = HRTIM_TIMPUSHPULLMODE_DISABLED;
  pTimerCfg.FaultEnable = HRTIM_TIMFAULTENABLE_NONE;
  pTimerCfg.FaultLock = HRTIM_TIMFAULTLOCK_READWRITE;
  pTimerCfg.DeadTimeInsertion = HRTIM_TIMDEADTIMEINSERTION_ENABLED;
  pTimerCfg.DelayedProtectionMode = HRTIM_TIMER_A_B_C_DELAYEDPROTECTION_DISABLED;
  pTimerCfg.UpdateTrigger = HRTIM_TIMUPDATETRIGGER_NONE;
  pTimerCfg.ResetTrigger = HRTIM_TIMRESETTRIGGER_NONE;
  pTimerCfg.ResetUpdate = HRTIM_TIMUPDATEONRESET_DISABLED;
  if (HAL_HRTIM_WaveformTimerConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, &pTimerCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformTimerConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_B, &pTimerCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformTimerConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, &pTimerCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pTimerCfg.DelayedProtectionMode = HRTIM_TIMER_D_E_DELAYEDPROTECTION_DISABLED;
  if (HAL_HRTIM_WaveformTimerConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, &pTimerCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pTimerCfg.DeadTimeInsertion = HRTIM_TIMDEADTIMEINSERTION_DISABLED;
  pTimerCfg.DelayedProtectionMode = HRTIM_TIMER_F_DELAYEDPROTECTION_DISABLED;
  if (HAL_HRTIM_WaveformTimerConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_F, &pTimerCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pCompareCfg.CompareValue = 0x28C;
  if (HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, HRTIM_COMPAREUNIT_1, &pCompareCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pCompareCfg.CompareValue = 0x51B;
  pCompareCfg.AutoDelayedMode = HRTIM_AUTODELAYEDMODE_REGULAR;
  pCompareCfg.AutoDelayedTimeout = 0x0000;

  if (HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, HRTIM_COMPAREUNIT_2, &pCompareCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pCompareCfg.CompareValue = 0x7A8;
  if (HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, HRTIM_COMPAREUNIT_3, &pCompareCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pDeadTimeCfg.Prescaler = HRTIM_TIMDEADTIME_PRESCALERRATIO_MUL4;
  pDeadTimeCfg.RisingValue = 0x100;
  pDeadTimeCfg.RisingSign = HRTIM_TIMDEADTIME_RISINGSIGN_POSITIVE;
  pDeadTimeCfg.RisingLock = HRTIM_TIMDEADTIME_RISINGLOCK_WRITE;
  pDeadTimeCfg.RisingSignLock = HRTIM_TIMDEADTIME_RISINGSIGNLOCK_WRITE;
  pDeadTimeCfg.FallingValue = 0x100;
  pDeadTimeCfg.FallingSign = HRTIM_TIMDEADTIME_FALLINGSIGN_POSITIVE;
  pDeadTimeCfg.FallingLock = HRTIM_TIMDEADTIME_FALLINGLOCK_WRITE;
  pDeadTimeCfg.FallingSignLock = HRTIM_TIMDEADTIME_FALLINGSIGNLOCK_WRITE;
  if (HAL_HRTIM_DeadTimeConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, &pDeadTimeCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_DeadTimeConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_B, &pDeadTimeCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pDeadTimeCfg.Prescaler = HRTIM_TIMDEADTIME_PRESCALERRATIO_MUL8;
  if (HAL_HRTIM_DeadTimeConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, &pDeadTimeCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pDeadTimeCfg.Prescaler = HRTIM_TIMDEADTIME_PRESCALERRATIO_MUL4;
  if (HAL_HRTIM_DeadTimeConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, &pDeadTimeCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pOutputCfg.Polarity = HRTIM_OUTPUTPOLARITY_HIGH;
  pOutputCfg.SetSource = HRTIM_OUTPUTSET_TIMPER;
  pOutputCfg.ResetSource = HRTIM_OUTPUTRESET_TIMCMP2;
  pOutputCfg.IdleMode = HRTIM_OUTPUTIDLEMODE_NONE;
  pOutputCfg.IdleLevel = HRTIM_OUTPUTIDLELEVEL_INACTIVE;
  pOutputCfg.FaultLevel = HRTIM_OUTPUTFAULTLEVEL_NONE;
  pOutputCfg.ChopperModeEnable = HRTIM_OUTPUTCHOPPERMODE_DISABLED;
  pOutputCfg.BurstModeEntryDelayed = HRTIM_OUTPUTBURSTMODEENTRY_REGULAR;
  if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, HRTIM_OUTPUT_TA1, &pOutputCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pOutputCfg.SetSource = HRTIM_OUTPUTSET_TIMCMP1;
  pOutputCfg.ResetSource = HRTIM_OUTPUTRESET_TIMPER;
  if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_B, HRTIM_OUTPUT_TB1, &pOutputCfg) != HAL_OK)
  {
    Error_Handler();
  }

  /*
   * TC1 повторяет фазу TA1 (группа A+C).
   * CMP1 таймера C равен CMP2 таймера A (0x51B).
   * Источники SET/RESET оставляем эквивалентными TA1.
   */
  pOutputCfg.SetSource = HRTIM_OUTPUTSET_TIMPER;
  pOutputCfg.ResetSource = HRTIM_OUTPUTRESET_TIMCMP1;
  if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, HRTIM_OUTPUT_TC1, &pOutputCfg) != HAL_OK)
  {
    Error_Handler();
  }

  /* TD1 сохраняет исходную фазу TB1 (группа B+D). */
  pOutputCfg.SetSource = HRTIM_OUTPUTSET_TIMCMP1;
  pOutputCfg.ResetSource = HRTIM_OUTPUTRESET_TIMPER;
  if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, HRTIM_OUTPUT_TD1, &pOutputCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pOutputCfg.SetSource = HRTIM_OUTPUTSET_NONE;
  pOutputCfg.ResetSource = HRTIM_OUTPUTRESET_NONE;
  if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_F, HRTIM_OUTPUT_TF1, &pOutputCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, HRTIM_OUTPUT_TA2, &pOutputCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_B, HRTIM_OUTPUT_TB2, &pOutputCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, HRTIM_OUTPUT_TC2, &pOutputCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformOutputConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, HRTIM_OUTPUT_TD2, &pOutputCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_TimeBaseConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_B, &pTimeBaseCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformTimerControl(&hhrtim1, HRTIM_TIMERINDEX_TIMER_B, &pTimerCtl) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_RollOverModeConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_B, HRTIM_TIM_FEROM_BOTH|HRTIM_TIM_BMROM_BOTH
                              |HRTIM_TIM_ADROM_BOTH|HRTIM_TIM_OUTROM_BOTH
                              |HRTIM_TIM_ROM_BOTH) != HAL_OK)
  {
    Error_Handler();
  }
  pCompareCfg.CompareValue = 0x51B;
  if (HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_B, HRTIM_COMPAREUNIT_1, &pCompareCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_TimeBaseConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, &pTimeBaseCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformTimerControl(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, &pTimerCtl) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_RollOverModeConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, HRTIM_TIM_FEROM_BOTH|HRTIM_TIM_BMROM_BOTH
                              |HRTIM_TIM_ADROM_BOTH|HRTIM_TIM_OUTROM_BOTH
                              |HRTIM_TIM_ROM_BOTH) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_C, HRTIM_COMPAREUNIT_1, &pCompareCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_TimeBaseConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, &pTimeBaseCfg) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformTimerControl(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, &pTimerCtl) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_RollOverModeConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, HRTIM_TIM_FEROM_BOTH|HRTIM_TIM_BMROM_BOTH
                              |HRTIM_TIM_ADROM_BOTH|HRTIM_TIM_OUTROM_BOTH
                              |HRTIM_TIM_ROM_BOTH) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_D, HRTIM_COMPAREUNIT_1, &pCompareCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pTimeBaseCfg.Period = 0xFFDF;
  pTimeBaseCfg.PrescalerRatio = HRTIM_PRESCALERRATIO_MUL32;
  if (HAL_HRTIM_TimeBaseConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_F, &pTimeBaseCfg) != HAL_OK)
  {
    Error_Handler();
  }
  pTimerCtl.UpDownMode = HRTIM_TIMERUPDOWNMODE_UP;
  if (HAL_HRTIM_WaveformTimerControl(&hhrtim1, HRTIM_TIMERINDEX_TIMER_F, &pTimerCtl) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN HRTIM1_Init 2 */

  /* USER CODE END HRTIM1_Init 2 */
  HAL_HRTIM_MspPostInit(&hhrtim1);

}

/**
  * @brief TIM15 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM15_Init(void)
{

  /* USER CODE BEGIN TIM15_Init 0 */

  /* USER CODE END TIM15_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM15_Init 1 */

  /* USER CODE END TIM15_Init 1 */
  htim15.Instance = TIM15;
  htim15.Init.Prescaler = 0;
  htim15.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim15.Init.Period = 65535;
  htim15.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim15.Init.RepetitionCounter = 0;
  htim15.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim15) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim15, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim15, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM15_Init 2 */

  /* USER CODE END TIM15_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */
  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 9600;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart3.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart3, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart3, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMAMUX1_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);
  /* DMA1_Channel2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel2_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel2_IRQn);
  /* DMA1_Channel3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);
  /* DMA1_Channel4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel4_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel4_IRQn);
  /* DMA1_Channel5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);
  /* DMA1_Channel6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel6_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel6_IRQn);
  /* DMA1_Channel7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel7_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel7_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, ERR_OUT_Pin|LED_1_Pin|LED_2_Pin|LED_3_Pin
                          |LED_4_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOF, LED_5_Pin|LED_6_Pin|LED_1F2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(DIRECT_GPIO_Port, DIRECT_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, START_Pin|DELAY_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : ERR_OUT_Pin LED_1_Pin LED_2_Pin LED_3_Pin
                           LED_4_Pin */
  GPIO_InitStruct.Pin = ERR_OUT_Pin|LED_1_Pin|LED_2_Pin|LED_3_Pin
                          |LED_4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pins : LED_5_Pin LED_6_Pin LED_1F2_Pin */
  GPIO_InitStruct.Pin = LED_5_Pin|LED_6_Pin|LED_1F2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /*Configure GPIO pin : EXT_INT_Pin */
  GPIO_InitStruct.Pin = EXT_INT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(EXT_INT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PE12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF15_EVENTOUT;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : DIRECT_Pin */
  GPIO_InitStruct.Pin = DIRECT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(DIRECT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : START_Pin DELAY_Pin */
  GPIO_InitStruct.Pin = START_Pin|DELAY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : BUTTON_Pin */
  GPIO_InitStruct.Pin = BUTTON_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BUTTON_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USART3 IRQ handler required by HAL_UARTEx_ReceiveToIdle_DMA(). */
void USART3_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart3);
}




void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart){Modbus_UART_TxCompleteCallback(huart);}
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart,uint16_t Size){Modbus_UART_RxEventCallback(huart,Size);}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart){Modbus_UART_ErrorCallback(huart);}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
        adc1_dma_count++;

    else if (hadc->Instance == ADC2)
        adc2_dma_count++;

    else if (hadc->Instance == ADC3)
        adc3_dma_count++;

    else if (hadc->Instance == ADC4)
        adc4_dma_count++;

    else if (hadc->Instance == ADC5)
        adc5_dma_count++;
}




static void HRTIM_ADC_CMP3_Init(void)
{
    HRTIM_CompareCfgTypeDef pCompareCfg = {0};

    /*
     * Current PWM:
     *
     * PER  = 2614
     * CMP2 = 1307
     *
     * PWM HIGH interval: PER -> CMP2
     *
     * Midpoint:
     *     (PER + CMP2) / 2
     *   = (2614 + 1307) / 2
     *   = 1960
     *   = 0x7A8
     */
    pCompareCfg.CompareValue = 0x7A8;

    pCompareCfg.AutoDelayedMode = HRTIM_AUTODELAYEDMODE_REGULAR;
    pCompareCfg.AutoDelayedTimeout = 0x0000;

    if (HAL_HRTIM_WaveformCompareConfig(
            &hhrtim1,
            HRTIM_TIMERINDEX_TIMER_A,
            HRTIM_COMPAREUNIT_3,
            &pCompareCfg) != HAL_OK)
    {
        Error_Handler();
    }
}



static void HRTIM_ADC_Trigger_Init(void)
{
    HRTIM_ADCTriggerCfgTypeDef pADCTriggerCfg = {0};

    pADCTriggerCfg.UpdateSource = HRTIM_ADCTRIGGERUPDATE_TIMER_A;
    pADCTriggerCfg.Trigger =
        HRTIM_ADCTRIGGEREVENT13_TIMERA_CMP3;

    if (HAL_HRTIM_ADCTriggerConfig(
            &hhrtim1,
            HRTIM_ADCTRIGGER_1,
            &pADCTriggerCfg) != HAL_OK)
    {
        Error_Handler();
    }

    MODIFY_REG(
        hhrtim1.Instance->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_A].TIMxCR2,
        HRTIM_TIMCR2_ADROM,
        HRTIM_TIMCR2_ADROM_0
    );

    /*
     * ADC trigger postscaler = 1 event
     */
    if (HAL_HRTIM_ADCPostScalerConfig(&hhrtim1, HRTIM_ADCTRIGGER_1,0x0) != HAL_OK)
    {
        Error_Handler();
    }
}








/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
  uint8_t dac_running = 0U;
  uint32_t dac_start_tick = 0U;

  (void)argument;

  for (;;)
  {
    /* PB8: idle = LOW, pressed = HIGH. */
    uint8_t button_pressed =
        (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_8) == GPIO_PIN_SET);

    if (button_pressed && !dac_running)
    {
      if (HAL_DAC_Start(&hdac2, DAC_CHANNEL_1) == HAL_OK)
      {
        dac_running = 1U;
        dac_start_tick = HAL_GetTick();
        (void)HAL_DAC_SetValue(&hdac2, DAC_CHANNEL_1,
                               DAC_ALIGN_12B_R, 0U);
      }
    }
    else if (!button_pressed && dac_running)
    {
      (void)HAL_DAC_SetValue(&hdac2, DAC_CHANNEL_1,
                             DAC_ALIGN_12B_R, 0U);
      (void)HAL_DAC_Stop(&hdac2, DAC_CHANNEL_1);
      dac_running = 0U;
    }

    if (dac_running)
    {
      DAC2_OUT1_Update(HAL_GetTick() - dac_start_tick);
    }

    Modbus_UpdateAdcRawRegisters();
    Modbus_CheckTimeout(&modbusPort);
    osDelay(1U);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_ADC_Monitor */
/**
* @brief Function implementing the AdcMonitoringTa thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_ADC_Monitor */
void ADC_Monitor(void *argument)
{
  /* USER CODE BEGIN ADC_Monitor */
  uint32_t old1 = 0U;
  uint32_t old2 = 0U;
  uint32_t old3 = 0U;
  uint32_t old4 = 0U;
  uint32_t old5 = 0U;
  uint32_t print_divider = 0U;
  uint32_t temperature_divider = 0U;

  (void)argument;

  for (;;)
  {
    uint16_t raw_vin;
    uint16_t raw_vout;
    uint16_t raw_u_half;
    uint16_t raw_inductor_1;
    uint16_t raw_inductor_2;
    uint16_t raw_battery;
    uint16_t raw_bus;
    uint32_t vin_mv;
    uint32_t vout_mv;
    uint32_t u_half_mv;
    int32_t vout_minus_mid_mv;
    uint32_t vout_minus_mid_abs_mv;

    /*
     * Copy the selected DMA ranks once per update. ADC DMA remains
     * circular and is not modified by this monitoring task.
     */
    raw_vin = adc1_dma[1];       /* ADC1_IN2: Vin */
    raw_vout = adc2_dma[1];      /* ADC2_IN5: Vout */
    raw_u_half = adc3_dma[1];    /* ADC3_IN2: U/2 */

    /* Токи снимаются с первого ранга соответствующих АЦП. */
    raw_inductor_1 = adc1_dma[0]; /* ADC1_IN1: ток дросселя 1 */
    raw_inductor_2 = adc2_dma[0]; /* ADC2_IN4: ток дросселя 2 */
    raw_battery = adc3_dma[0];    /* ADC3_IN3: ток батареи */
    raw_bus = adc4_dma[0];        /* ADC4_IN1: ток шины */

    g_current_inductor_1_a =
        Current_RawToAmps(raw_inductor_1, CURRENT_ZERO_ADC_IL1);
    g_current_inductor_2_a =
        Current_RawToAmps(raw_inductor_2, CURRENT_ZERO_ADC_IL2);
    g_current_battery_a =
        Current_RawToAmps(raw_battery, CURRENT_ZERO_ADC_BATTERY);
    g_current_bus_a =
        Current_RawToAmps(raw_bus, CURRENT_ZERO_ADC_BUS);

    Modbus_UpdateCurrentRegisters();

    /* Slow-path conversion only: never called from ADC/HRTIM IRQs. */
    g_adc_vin_v = (float)raw_vin * ADC_VIN_VOLTS_PER_COUNT;
    g_adc_vout_v = (float)raw_vout * ADC_VOUT_VOLTS_PER_COUNT;
    g_adc_u_half_v = (float)raw_u_half * ADC_U_HALF_VOLTS_PER_COUNT;
    g_adc_vout_minus_mid_v = g_adc_vout_v - g_adc_u_half_v;

    /* Publish voltage values to Modbus FC04 registers 01-03. */
    Modbus_UpdateVoltageRegisters();

    /* Мощности и КПД обновляются вместе с измерениями каждые 10 мс. */
    Modbus_UpdatePowerRegisters();

    /*
     * NTC sampling is decimated to 100 ms. ADC4_IN2 is Rank 2;
     * ADC5_IN10 is Rank 1 (verified in MX_ADC4/5_Init).
     */
    if (++temperature_divider >= NTC_UPDATE_DIVIDER)
    {
      temperature_divider = 0U;
      NTC_UpdateModbusRegisters(adc4_dma[1], adc5_dma[0]);
    }
    /* Integer millivolts avoid requiring float support in printf. */
    vin_mv = (uint32_t)(g_adc_vin_v * 1000.0f + 0.5f);
    vout_mv = (uint32_t)(g_adc_vout_v * 1000.0f + 0.5f);
    u_half_mv = (uint32_t)(g_adc_u_half_v * 1000.0f + 0.5f);
    vout_minus_mid_mv = (int32_t)(g_adc_vout_minus_mid_v * 1000.0f +
                                  ((g_adc_vout_minus_mid_v >= 0.0f) ? 0.5f : -0.5f));
    vout_minus_mid_abs_mv = (uint32_t)((vout_minus_mid_mv < 0) ?
                                      -vout_minus_mid_mv : vout_minus_mid_mv);

    /*
     * Update calculated values every 10 ms. Keep diagnostic UART
     * output at one report per 100 iterations (approximately 1 s).
     */
    if (++print_divider >= 100U)
    {
      print_divider = 0U;

      printf(
          "\r\n"
          "ADC1: %4u %4u  DMA=%lu\r\n"
          "ADC2: %4u %4u  DMA=%lu\r\n"
          "ADC3: %4u %4u  DMA=%lu\r\n"
          "ADC4: %4u %4u  DMA=%lu\r\n"
          "ADC5: %4u %4u  DMA=%lu\r\n"
          "ERR : %08lX %08lX %08lX %08lX %08lX\r\n",
          adc1_dma[0], adc1_dma[1], adc1_dma_count,
          adc2_dma[0], adc2_dma[1], adc2_dma_count,
          adc3_dma[0], adc3_dma[1], adc3_dma_count,
          adc4_dma[0], adc4_dma[1], adc4_dma_count,
          adc5_dma[0], adc5_dma[1], adc5_dma_count,
          HAL_ADC_GetError(&hadc1),
          HAL_ADC_GetError(&hadc2),
          HAL_ADC_GetError(&hadc3),
          HAL_ADC_GetError(&hadc4),
          HAL_ADC_GetError(&hadc5)
      );

      printf(
          "VOLT: Vin=%lu.%03lu V  Vout=%lu.%03lu V  "
          "Mid=%lu.%03lu V  Vout-Mid=%s%lu.%03lu V\r\n",
          vin_mv / 1000U, vin_mv % 1000U,
          vout_mv / 1000U, vout_mv % 1000U,
          u_half_mv / 1000U, u_half_mv % 1000U,
          (vout_minus_mid_mv < 0) ? "-" : "",
          vout_minus_mid_abs_mv / 1000U, vout_minus_mid_abs_mv % 1000U
      );

      printf(
          "NTC: T1=%d dC  T2=%d dC (0.1 degC/register)\r\n",
          (int16_t)modbusPort.inputRegisters[MODBUS_INPUT_REG_TEMPERATURE_1],
          (int16_t)modbusPort.inputRegisters[MODBUS_INPUT_REG_TEMPERATURE_2]
      );

      printf("CURR: ");
      Current_PrintValue("IL1", g_current_inductor_1_a);
      printf("  ");
      Current_PrintValue("IL2", g_current_inductor_2_a);
      printf("  ");
      Current_PrintValue("BAT", g_current_battery_a);
      printf("  ");
      Current_PrintValue("BUS", g_current_bus_a);
      printf("\r\n");

      printf(
          "ADC state: %08lX %08lX %08lX %08lX %08lX\r\n",
          HAL_ADC_GetState(&hadc1),
          HAL_ADC_GetState(&hadc2),
          HAL_ADC_GetState(&hadc3),
          HAL_ADC_GetState(&hadc4),
          HAL_ADC_GetState(&hadc5)
      );

      if (adc1_dma_count != old1 ||
          adc2_dma_count != old2 ||
          adc3_dma_count != old3 ||
          adc4_dma_count != old4 ||
          adc5_dma_count != old5)
      {
        printf("ADC DMA IS RUNNING\r\n");
      }
      else
      {
        printf("WARNING: ADC DMA COUNTERS NOT CHANGING\r\n");
      }

      old1 = adc1_dma_count;
      old2 = adc2_dma_count;
      old3 = adc3_dma_count;
      old4 = adc4_dma_count;
      old5 = adc5_dma_count;
    }

    osDelay(10U);
  }
  /* USER CODE END ADC_Monitor */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
	  LED_4_ON;
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
