#include "main.h"
#include "../libreria_oled/SSD1306.h"
#include "../libreria_oled/fonts.h"
#include <string.h>
#include <stdio.h>

UART_HandleTypeDef huart1;
I2C_HandleTypeDef  hi2c1;
I2C_HandleTypeDef  hi2c2;
ADC_HandleTypeDef  hadc1;
TIM_HandleTypeDef  htim2;

uint8_t rx_data;

#define ADXL345_ADDR        (0x53 << 1)
#define ADXL345_REG_DEVID   0x00
#define ADXL345_REG_POWER   0x2D
#define ADXL345_REG_FORMAT  0x31
#define ADXL345_REG_DATAX0  0x32
#define TRIG_PIN        GPIO_PIN_4
#define TRIG_PORT       GPIOA
#define ECHO_PIN        GPIO_PIN_3
#define ECHO_PORT       GPIOA
#define IMPACTO_PIN     GPIO_PIN_4
#define IMPACTO_PORT    GPIOB
#define BOTON_PIN       GPIO_PIN_14
#define BOTON_PORT      GPIOB

typedef enum {
    MODO_TECNICO     = 0,
    MODO_COMPETENCIA = 1
} Modo_t;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2C2_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);
void     I2C_Scan(void);
uint8_t  ADXL345_Init(void);
void     ADXL345_ReadXYZ(int16_t *x, int16_t *y, int16_t *z);
uint32_t HC_SR04_Read(void);
uint16_t ADC_ReadPot(void);
uint8_t  Impacto_Read(void);
uint8_t  Boton_Presionado(void);


void Cara_Neutra(void);
void Cara_Lucha(void);
void Cara_Dolor(void);


void Mostrar_Modo_Tecnico(int16_t ax, int16_t ay, int16_t az,
                          uint32_t dist, uint16_t pot, uint8_t imp);
void Mostrar_Modo_Competencia(uint8_t impacto);


int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART1_UART_Init();
    MX_I2C1_Init();
    MX_I2C2_Init();
    MX_ADC1_Init();
    MX_TIM2_Init();

    delay_us_dwt_init();
    HAL_Delay(200);

    HAL_UART_Transmit(&huart1, (uint8_t*)"System Ready\r\n", 14, HAL_MAX_DELAY);
    HAL_UART_Transmit(&huart1, (uint8_t*)"I2C Ready\r\n",    11, HAL_MAX_DELAY);

    I2C_Scan();


    OLED_init();
    HAL_UART_Transmit(&huart1, (uint8_t*)"OLED Ready\r\n", 12, HAL_MAX_DELAY);
    OLED_clear_screen();
    OLED_print_text(0, 0, (unsigned char*)"Iniciando...", font1);


    HAL_Delay(500);
    if (ADXL345_Init())
        HAL_UART_Transmit(&huart1, (uint8_t*)"ADXL345 Ready\r\n", 15, HAL_MAX_DELAY);
    else
        HAL_UART_Transmit(&huart1, (uint8_t*)"ADXL345 ERROR\r\n", 15, HAL_MAX_DELAY);

    HAL_TIM_Base_Start(&htim2);
    HAL_UART_Receive_IT(&huart1, &rx_data, 1);


    int16_t  ax, ay, az;
    uint32_t distancia;
    uint16_t pot;
    uint8_t  impacto;
    char     msg[80];
    int      len;

    Modo_t   modo          = MODO_TECNICO;
    uint8_t  boton_prev    = 1;
    uint32_t ultimo_cambio = 0;


    OLED_clear_screen();
    OLED_print_text(10, 2, (unsigned char*)"SumoBot", font1);
    OLED_print_text(4,  4, (unsigned char*)"Modo Tecnico", font1);
    HAL_Delay(1500);


    while (1)
    {

        distancia = HC_SR04_Read();
        pot       = ADC_ReadPot();
        impacto   = Impacto_Read();
        ADXL345_ReadXYZ(&ax, &ay, &az);


        uint8_t boton_actual = HAL_GPIO_ReadPin(BOTON_PORT, BOTON_PIN);
        uint32_t ahora = HAL_GetTick();

        if (boton_actual == 1)
        {
            boton_prev = 1;
        }
        else if (boton_prev == 1 && (ahora - ultimo_cambio) > 200)
        {

            modo = (modo == MODO_TECNICO) ? MODO_COMPETENCIA : MODO_TECNICO;
            ultimo_cambio = ahora;
            boton_prev = 0;

            if (modo == MODO_TECNICO)
                HAL_UART_Transmit(&huart1,
                    (uint8_t*)">> Modo Tecnico\r\n", 17, 100);
            else
                HAL_UART_Transmit(&huart1,
                    (uint8_t*)">> Modo Competencia\r\n", 21, 100);
        }
        boton_prev = boton_actual;


        if (modo == MODO_TECNICO)
        {

            len = sprintf(msg,
                "Dist:%3lucm | Pot:%4d | Imp:%d | X:%d Y:%d Z:%d\r\n",
                distancia, pot, impacto, ax, ay, az);
            HAL_UART_Transmit(&huart1, (uint8_t*)msg, len, 100);


            Mostrar_Modo_Tecnico(ax, ay, az, distancia, pot, impacto);
        }
        else
        {

            Mostrar_Modo_Competencia(impacto);
        }

        HAL_Delay(300);
    }
}


void Mostrar_Modo_Tecnico(int16_t ax, int16_t ay, int16_t az,
                          uint32_t dist, uint16_t pot, uint8_t imp)
{
    char linea[22];

    OLED_clear_screen();
    OLED_print_text(0, 0, (unsigned char*)"== Modo Tecnico ==", font1);

    sprintf(linea, "Dist: %3lu cm  ", dist);
    OLED_print_text(0, 1, (unsigned char*)linea, font1);

    sprintf(linea, "Pot:  %4d    ", pot);
    OLED_print_text(0, 2, (unsigned char*)linea, font1);

    if (imp)
        OLED_print_text(0, 3, (unsigned char*)"Impacto: SI !!", font1);
    else
        OLED_print_text(0, 3, (unsigned char*)"Impacto: no   ", font1);

    sprintf(linea, "AX: %6d   ", ax);
    OLED_print_text(0, 4, (unsigned char*)linea, font1);

    sprintf(linea, "AY: %6d   ", ay);
    OLED_print_text(0, 5, (unsigned char*)linea, font1);

    sprintf(linea, "AZ: %6d   ", az);
    OLED_print_text(0, 6, (unsigned char*)linea, font1);
}


void Mostrar_Modo_Competencia(uint8_t impacto)
{



    static uint8_t  turno        = 0;
    static uint32_t ultimo_turno = 0;

    if (impacto)
    {
        Cara_Dolor();
        turno = 0;
    }
    else
    {

        if ((HAL_GetTick() - ultimo_turno) > 1500)
        {
            turno        = !turno;
            ultimo_turno = HAL_GetTick();
        }

        if (turno == 0)
            Cara_Neutra();
        else
            Cara_Lucha();
    }
}




void Cara_Neutra(void)
{
    OLED_clear_screen();

    OLED_Draw_Circle(64, 32, 28, NO, ON);


    OLED_Draw_Circle(50, 24, 5, YES, ON);


    OLED_Draw_Circle(78, 24, 5, YES, ON);


    OLED_Draw_Line(48, 43, 80, 43, ON);

    OLED_UpdateScreen();
}


void Cara_Lucha(void)
{
    OLED_clear_screen();


    OLED_Draw_Circle(64, 32, 28, NO, ON);


    OLED_Draw_Line(40, 18, 58, 22, ON);


    OLED_Draw_Line(70, 22, 88, 18, ON);


    OLED_Draw_Rectangle(44, 23, 56, 30, YES, ON, SQUARE);


    OLED_Draw_Rectangle(72, 23, 84, 30, YES, ON, SQUARE);


    OLED_Draw_Line(48, 42, 56, 46, ON);
    OLED_Draw_Line(56, 46, 72, 46, ON);
    OLED_Draw_Line(72, 46, 80, 42, ON);

    OLED_UpdateScreen();
}


void Cara_Dolor(void)
{
    OLED_clear_screen();


    OLED_Draw_Circle(64, 32, 28, NO, ON);


    OLED_Draw_Line(44, 20, 56, 30, ON);
    OLED_Draw_Line(44, 30, 56, 20, ON);

    OLED_Draw_Line(72, 20, 84, 30, ON);
    OLED_Draw_Line(72, 30, 84, 20, ON);

    OLED_Draw_Line(48, 44, 54, 40, ON);
    OLED_Draw_Line(54, 40, 62, 48, ON);
    OLED_Draw_Line(62, 48, 70, 40, ON);
    OLED_Draw_Line(70, 40, 76, 44, ON);

    OLED_Draw_Line(30, 10, 38, 18, ON);
    OLED_Draw_Line(90, 10, 98, 18, ON);
    OLED_Draw_Line(60, 1,  68, 8,  ON);

    OLED_UpdateScreen();
}


uint32_t HC_SR04_Read(void)
{
    uint32_t tiempo  = 0;
    uint32_t timeout = 0;

    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);
    delay_us(2);
    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_SET);
    delay_us(10);
    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);

    timeout = 0;
    while (HAL_GPIO_ReadPin(ECHO_PORT, ECHO_PIN) == GPIO_PIN_RESET)
    {
        timeout++;
        if (timeout > 30000) return 999;
    }

    DWT->CYCCNT = 0;
    timeout = 0;
    while (HAL_GPIO_ReadPin(ECHO_PORT, ECHO_PIN) == GPIO_PIN_SET)
    {
        timeout++;
        if (timeout > 30000) return 999;
    }
    tiempo = DWT->CYCCNT;

    return (tiempo / 4176);
}

uint16_t ADC_ReadPot(void)
{
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    uint16_t val = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    return val;
}

uint8_t Impacto_Read(void)
{
    return (HAL_GPIO_ReadPin(IMPACTO_PORT, IMPACTO_PIN) == GPIO_PIN_RESET) ? 1 : 0;
}

uint8_t Boton_Presionado(void)
{
    return (HAL_GPIO_ReadPin(BOTON_PORT, BOTON_PIN) == GPIO_PIN_RESET) ? 1 : 0;
}


uint8_t ADXL345_Init(void)
{
    uint8_t id  = 0;
    uint8_t reg = 0;

    HAL_I2C_Mem_Read(&hi2c2, ADXL345_ADDR,
                     ADXL345_REG_DEVID, I2C_MEMADD_SIZE_8BIT,
                     &id, 1, 100);
    if (id != 0xE5) return 0;

    reg = 0x00;
    HAL_I2C_Mem_Write(&hi2c2, ADXL345_ADDR,
                      ADXL345_REG_FORMAT, I2C_MEMADD_SIZE_8BIT,
                      &reg, 1, 100);
    reg = 0x08;
    HAL_I2C_Mem_Write(&hi2c2, ADXL345_ADDR,
                      ADXL345_REG_POWER, I2C_MEMADD_SIZE_8BIT,
                      &reg, 1, 100);
    return 1;
}

void ADXL345_ReadXYZ(int16_t *x, int16_t *y, int16_t *z)
{
    uint8_t raw[6];
    HAL_I2C_Mem_Read(&hi2c2, ADXL345_ADDR,
                     ADXL345_REG_DATAX0, I2C_MEMADD_SIZE_8BIT,
                     raw, 6, 100);
    *x = (int16_t)((raw[1] << 8) | raw[0]);
    *y = (int16_t)((raw[3] << 8) | raw[2]);
    *z = (int16_t)((raw[5] << 8) | raw[4]);
}


void I2C_Scan(void)
{
    char    msg[60];
    int     len;
    uint8_t found = 0;

    HAL_UART_Transmit(&huart1, (uint8_t*)"-- Scan I2C1 --\r\n", 17, 100);
    for (uint8_t addr = 0x01; addr < 0x7F; addr++)
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr<<1), 3, 50) == HAL_OK)
        {
            len = sprintf(msg, "I2C1: 0x%02X\r\n", addr);
            HAL_UART_Transmit(&huart1, (uint8_t*)msg, len, 100);
            found++;
        }

    HAL_UART_Transmit(&huart1, (uint8_t*)"-- Scan I2C2 --\r\n", 17, 100);
    for (uint8_t addr = 0x01; addr < 0x7F; addr++)
        if (HAL_I2C_IsDeviceReady(&hi2c2, (uint16_t)(addr<<1), 3, 50) == HAL_OK)
        {
            len = sprintf(msg, "I2C2: 0x%02X\r\n", addr);
            HAL_UART_Transmit(&huart1, (uint8_t*)msg, len, 100);
            found++;
        }

    len = sprintf(msg, "Total: %d dispositivo(s)\r\n", found);
    HAL_UART_Transmit(&huart1, (uint8_t*)msg, len, 100);
}


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
        HAL_UART_Receive_IT(&huart1, &rx_data, 1);
}

static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};


    GPIO_InitStruct.Pin   = GPIO_PIN_13;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);


    GPIO_InitStruct.Pin   = TRIG_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(TRIG_PORT, &GPIO_InitStruct);
    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);


    GPIO_InitStruct.Pin  = ECHO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(ECHO_PORT, &GPIO_InitStruct);


    GPIO_InitStruct.Pin  = IMPACTO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(IMPACTO_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin  = BOTON_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(BOTON_PORT, &GPIO_InitStruct);
}

static void MX_USART1_UART_Init(void)
{
    __HAL_RCC_USART1_CLK_ENABLE();
    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = 115200;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart1);
}

static void MX_ADC1_Init(void)
{
    __HAL_RCC_ADC1_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin  = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    hadc1.Instance                   = ADC1;
    hadc1.Init.ScanConvMode          = ADC_SCAN_DISABLE;
    hadc1.Init.ContinuousConvMode    = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion       = 1;
    HAL_ADC_Init(&hadc1);

    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel      = ADC_CHANNEL_0;
    sConfig.Rank         = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
}

static void MX_TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();
    htim2.Instance               = TIM2;
    htim2.Init.Prescaler         = 71;
    htim2.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2.Init.Period            = 0xFFFF;
    htim2.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_Base_Init(&htim2);
}

static void MX_I2C1_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_I2C1_FORCE_RESET();
    HAL_Delay(10);
    __HAL_RCC_I2C1_RELEASE_RESET();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin   = GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    hi2c1.Instance             = I2C1;
    hi2c1.Init.ClockSpeed      = 100000;
    hi2c1.Init.DutyCycle       = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1     = 0;
    hi2c1.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2     = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;
    HAL_I2C_Init(&hi2c1);
}

static void MX_I2C2_Init(void)
{
    __HAL_RCC_I2C2_CLK_ENABLE();
    __HAL_RCC_I2C2_FORCE_RESET();
    HAL_Delay(10);
    __HAL_RCC_I2C2_RELEASE_RESET();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin   = GPIO_PIN_10 | GPIO_PIN_11;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    hi2c2.Instance             = I2C2;
    hi2c2.Init.ClockSpeed      = 100000;
    hi2c2.Init.DutyCycle       = I2C_DUTYCYCLE_2;
    hi2c2.Init.OwnAddress1     = 0;
    hi2c2.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c2.Init.OwnAddress2     = 0;
    hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c2.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;
    HAL_I2C_Init(&hi2c2);
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.HSIState       = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL     = RCC_PLL_MUL9;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);
    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                     | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {}
}
