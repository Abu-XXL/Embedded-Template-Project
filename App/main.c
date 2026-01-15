#include "main.h"


void SystemClock_Config(void);

int main(void)
{
  HAL_Init();                 // 系统初始化: SysTick(HSI-8MHz-1ms)、NVIC
  SystemClock_Config();       // CubeMX Generate 时钟树初始化
  MX_GPIO_Init();             // CubeMX Generate GPIO 外设时钟初始化

  MX_USART1_UART_Init();      // CubeMX Generate USART1 外设初始化：波特率、T/RX 引脚模式、总中断等
  MX_USART3_UART_Init();

  task_tick_init();           // 任务时间戳初始化
  task_module_stream_init();  // 模块通信初始化 
  
  while (1)
  {
    // 定时发送任务
    if(HAL_GetTick() - task_get_electrical_Meter_tick() >= ELECTRICALMETER_TASK_PERIOD_MS)
    {
      task_set_electrical_Meter_tick(HAL_GetTick());
      electrical_meter_command_task();
    }

    if(HAL_GetTick() - task_get_pipe_air_velocity_tick() >= PIPEAIRVELOCITY_TASK_PERIOD_MS)
    {
      task_set_pipe_air_velocity_tick(HAL_GetTick());
      pipe_air_velocity_command_task();
    }

    if(HAL_GetTick() - task_get_temperature_tick() >= TEMPERATURE_TASK_PERIOD_MS)
    {
      task_set_temperature_tick(HAL_GetTick());
      temperature_command_task();
    }

    // if(HAL_GetTick() - task_get_data_tick() >= DATA_TASK_PERIOD_MS)
    // {
    //   uint16_t pv,sv;
    //   task_set_data_tick(HAL_GetTick());
    //   data_updata_task(&pv,&sv);
    //   printf("pv: %d\tsv: %d\t\n",pv,sv);
    // }

    // 数据接收协议解析
    stream_service_task();
  }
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

/**
  * @brief  重定向 printf 的输出到串口
  * @param  ch 要发送的字符
  * @param  f  文件指针（标准库要求的参数，一般不使用）
  * @retval 返回发送的字符
  */
int fputc(int ch, FILE *f)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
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
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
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
