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
#include "lwip.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ksz8081.h"     /* PHY driver: link detection, speed/duplex */
#include "app_mqtt.h"    /* MQTT client: connect, publish */
#include "fake_gps.h"    /* simulated GPS: route through Gothenburg */
#include <stdio.h>       /* snprintf */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* Smart City object definition */
#define OBJ_ID          "car-001"
#define OBJ_TYPE        "vehicle"
#define OBJ_NAME        "Hitachi Test Car"
/* String-literal concatenation: becomes "smartcity/objects/car-001/location" */
#define TOPIC_LOCATION  "smartcity/objects/" OBJ_ID "/location"
#define TOPIC_TELEMETRY "car/telemetry"

/* Main loop timing: 1 tick = 200 ms */
#define LOOP_PERIOD_MS        200U
#define MQTT_RETRY_TICKS       25U   /* 5 s between connect attempts */
#define TELEMETRY_EVERY_TICKS   5U   /* 1 s */
#define LOCATION_EVERY_TICKS   10U   /* 2 s */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart3;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* USER CODE BEGIN PV */
extern ETH_HandleTypeDef heth;        /* defined in ethernetif.c */
extern struct netif gnetif;           /* defined in lwip.c       */
static volatile int boot_stage = 0;   /* 0 = clock setup, 1 = Ethernet setup (for Error_Handler LEDs) */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART3_UART_Init(void);
void StartDefaultTask(void *argument);

/* USER CODE BEGIN PFP */
static void StatusLed_Init(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* Write a micro-degree value as text, e.g. 57697000 -> "57.697000".
 * Works for negative values too (e.g. -33500000 -> "-33.500000").
 * Integer math is used because newlib-nano's printf has no %f by default. */
static int FormatE6(char *buf, size_t size, int32_t v)
{
  const char *sign = (v < 0) ? "-" : "";
  uint32_t a = (v < 0) ? (uint32_t)(-(int64_t)v) : (uint32_t)v;
  return snprintf(buf, size, "%s%lu.%06lu", sign,
                  (unsigned long)(a / 1000000U), (unsigned long)(a % 1000000U));
}

/* Build the location payload defined by the assignment:
 * {"id":"car-001","type":"vehicle","name":"Hitachi Test Car","latitude":..,"longitude":..} */
static void BuildLocationJson(char *buf, size_t size, const GeoPoint *p)
{
  char lat[16];
  char lon[16];

  FormatE6(lat, sizeof(lat), p->lat_e6);
  FormatE6(lon, sizeof(lon), p->lon_e6);

  snprintf(buf, size,
           "{\"id\":\"%s\",\"type\":\"%s\",\"name\":\"%s\","
           "\"latitude\":%s,\"longitude\":%s}",
           OBJ_ID, OBJ_TYPE, OBJ_NAME, lat, lon);
}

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
  StatusLed_Init();                                      /* LEDs first, so they can show errors */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);   /* orange: clock setup done */
  boot_stage = 1;
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */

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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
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
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
/* Discovery board LEDs: PD12 green, PD13 orange, PD14 red, PD15 blue */
static void StatusLed_Init(void)
{
  __HAL_RCC_GPIOD_CLK_ENABLE();
  GPIO_InitTypeDef led = {0};
  led.Pin   = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
  led.Mode  = GPIO_MODE_OUTPUT_PP;
  led.Pull  = GPIO_NOPULL;
  led.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &led);
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  *         Supervises the Ethernet link and the MQTT connection, and
  *         publishes telemetry (1 s) and the fake GPS location (2 s).
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* init code for LWIP */
  MX_LWIP_Init();
  /* USER CODE BEGIN 5 */
  /* MX_LWIP_Init() is done; KSZ8081_PreInit() already ran in HAL_ETH_MspInit(). */
  HAL_GPIO_WritePin(GPIOD, (KSZ8081_GetAddress() >= 0) ? GPIO_PIN_12 : GPIO_PIN_14,
                    GPIO_PIN_SET);              /* green = PHY found, red = not found */

  uint32_t tick = 0;          /* loop counter, 1 tick = 200 ms */
  uint32_t mqtt_retry = 0;    /* ticks to wait before the next connect attempt */
  char payload[160];          /* JSON buffer (the location JSON is ~125 chars) */

  for (;;)
  {
    tick++;

    /* 1) Ethernet: poll the PHY; start/stop the MAC + netif when the cable changes. */
    KSZ8081_LinkProcess(&heth, &gnetif);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15,
                      KSZ8081_IsLinkUp() ? GPIO_PIN_SET : GPIO_PIN_RESET);  /* blue = link */

    /* 2) MQTT: if the link is up but we are not connected, retry every 5 s. */
    if (KSZ8081_IsLinkUp() && !AppMqtt_IsConnected()) {
      if (mqtt_retry == 0U) {
        AppMqtt_Start();
        mqtt_retry = MQTT_RETRY_TICKS;
      } else {
        mqtt_retry--;
      }
    }

    /* 3) Telemetry: once per second. */
    if (((tick % TELEMETRY_EVERY_TICKS) == 0U) && AppMqtt_IsConnected()) {
      /* snprintf never writes past the buffer (sprintf could overflow it). */
      snprintf(payload, sizeof(payload),
               "{\"id\":\"%s\",\"uptime\":%lu}",
               OBJ_ID, (unsigned long)(HAL_GetTick() / 1000U));
      (void)AppMqtt_Publish(TOPIC_TELEMETRY, payload);
    }

    /* 4) Location: every 2 s, publish the next fake GPS point. */
    if (((tick % LOCATION_EVERY_TICKS) == 0U) && AppMqtt_IsConnected()) {
      GeoPoint fix;
      if (FakeGps_GetFix(&fix) == 0) {
        BuildLocationJson(payload, sizeof(payload), &fix);
        (void)AppMqtt_Publish(TOPIC_LOCATION, payload);
      }
    }

    /* 5) Heartbeat: orange toggles every 400 ms while this task is alive. */
    if ((tick % 2U) == 0U) {
      HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_13);
    }

    osDelay(LOOP_PERIOD_MS);                    /* give CPU time to other tasks */
  }
  /* USER CODE END 5 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* Red = error; red + blue = error during Ethernet setup. Green is kept as it was.
   * Registers are written directly, because HAL may be in a bad state here. */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  GPIOD->MODER = (GPIOD->MODER & ~(0xFFU << 24)) | (0x55U << 24);
  GPIOD->ODR   = (GPIOD->ODR & ~(0xEU << 12)) | (1U << 14) | ((boot_stage == 1) ? (1U << 15) : 0U);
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
