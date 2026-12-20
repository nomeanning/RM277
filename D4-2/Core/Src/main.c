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
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define FLUSH_IDLE_MS 100
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t line[1024];
uint16_t line_len = 0;
uint32_t data_len = 0;
uint32_t last_rx = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void w25_init(void);
void w25_read(uint32_t addr, uint8_t *buf, uint16_t len);
void w25_save_len(uint32_t len);
void uart_print(const char *s);
void flush_digits(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_SPI1_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  uint8_t ch;
  uint8_t buf[128];
  uint32_t pos;
  uint16_t n;

  HAL_Delay(100);
  w25_init();
  uart_print("READY\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    if (HAL_UART_Receive(&huart2, &ch, 1, 5) == HAL_OK)
    {
      last_rx = HAL_GetTick();
      if (ch >= '0' && ch <= '9')
      {
        if (line_len >= sizeof(line) - 1)
        {
          flush_digits();
        }
        line[line_len] = ch;
        line_len++;
      }
      else if (ch == '\r' || ch == '\n')
      {
        flush_digits();
      }
      else if (ch == 'C')
      {
        line_len = 0;
        data_len = 0;
        w25_save_len(0);
        uart_print("OK\r\n");
      }
      else if (ch == 'R')
      {
        flush_digits();
        if (data_len == 0)
        {
          uart_print("EMPTY\r\n");
        }
        pos = 0;
        while (pos < data_len)
        {
          n = (uint16_t)(data_len - pos);
          if (n > sizeof(buf))
          {
            n = (uint16_t)sizeof(buf);
          }
          w25_read(0x001000 + pos, buf, n);
          HAL_UART_Transmit(&huart2, buf, n, 1000);
          pos += n;
        }
      }
      else if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))
      {
        uart_print("ERROR\r\n");
      }
    }
    else if (line_len > 0 && (HAL_GetTick() - last_rx >= FLUSH_IDLE_MS))
    {
      flush_digits();
    }
    /* Other non-digit, non-letter characters are ignored */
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void uart_print(const char *s)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)s, (uint16_t)strlen(s), 1000);
}

uint8_t w25_read_sr1(void)
{
  uint8_t cmd = 0x05;
  uint8_t sr;

  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
  HAL_SPI_Receive(&hspi1, &sr, 1, 100);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
  return sr;
}

void w25_wait_busy(void)
{
  uint32_t t;

  t = HAL_GetTick();
  while ((w25_read_sr1() & 0x01) && (HAL_GetTick() - t < 1000))
  {
  }
}

void w25_write_enable(void)
{
  uint8_t cmd = 0x06;

  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}

void w25_sector_erase(uint32_t addr)
{
  uint8_t cmd[4];

  w25_write_enable();
  cmd[0] = 0x20;
  cmd[1] = (uint8_t)(addr >> 16);
  cmd[2] = (uint8_t)(addr >> 8);
  cmd[3] = (uint8_t)addr;
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1, cmd, 4, 100);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
  w25_wait_busy();
}

void w25_page_program(uint32_t addr, const uint8_t *buf, uint16_t len)
{
  uint8_t cmd[4];

  w25_write_enable();
  cmd[0] = 0x02;
  cmd[1] = (uint8_t)(addr >> 16);
  cmd[2] = (uint8_t)(addr >> 8);
  cmd[3] = (uint8_t)addr;
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1, cmd, 4, 100);
  HAL_SPI_Transmit(&hspi1, (uint8_t *)buf, len, 1000);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
  w25_wait_busy();
}

void w25_read(uint32_t addr, uint8_t *buf, uint16_t len)
{
  uint8_t cmd[4];

  cmd[0] = 0x03;
  cmd[1] = (uint8_t)(addr >> 16);
  cmd[2] = (uint8_t)(addr >> 8);
  cmd[3] = (uint8_t)addr;
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
  HAL_SPI_Transmit(&hspi1, cmd, 4, 100);
  HAL_SPI_Receive(&hspi1, buf, len, 1000);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
}

void w25_write(uint32_t addr, const uint8_t *buf, uint16_t len)
{
  uint16_t n;
  uint16_t chunk;

  n = 0;
  while (n < len)
  {
    if (((addr + n) & 0x0FFF) == 0)
    {
      w25_sector_erase(addr + n);
    }
    chunk = (uint16_t)(256 - ((addr + n) & 0xFF));
    if (chunk > len - n)
    {
      chunk = len - n;
    }
    w25_page_program(addr + n, buf + n, chunk);
    n += chunk;
  }
}

void w25_save_len(uint32_t len)
{
  uint8_t hdr[8];

  hdr[0] = 'W';
  hdr[1] = '2';
  hdr[2] = '5';
  hdr[3] = 'Q';
  hdr[4] = (uint8_t)len;
  hdr[5] = (uint8_t)(len >> 8);
  hdr[6] = (uint8_t)(len >> 16);
  hdr[7] = (uint8_t)(len >> 24);
  w25_sector_erase(0x000000);
  w25_page_program(0x000000, hdr, 8);
}

void w25_init(void)
{
  uint8_t hdr[8];
  uint32_t len;

  w25_read(0x000000, hdr, 8);
  len = ((uint32_t)hdr[4]) | ((uint32_t)hdr[5] << 8) | ((uint32_t)hdr[6] << 16) | ((uint32_t)hdr[7] << 24);
  if (hdr[0] == 'W' && hdr[1] == '2' && hdr[2] == '5' && hdr[3] == 'Q' && len <= 0x100000)
  {
    data_len = len;
  }
  else
  {
    data_len = 0;
    w25_save_len(0);
  }
}

void flush_digits(void)
{
  if (line_len == 0)
  {
    return;
  }
  if (data_len + line_len > 0x100000)
  {
    uart_print("FULL\r\n");
    line_len = 0;
    return;
  }
  w25_write(0x001000 + data_len, line, line_len);
  data_len += line_len;
  w25_save_len(data_len);
  line_len = 0;
  uart_print("OK\r\n");
}
/* USER CODE END 4 */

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
