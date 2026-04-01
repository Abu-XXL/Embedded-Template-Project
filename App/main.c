#include "main.h"

#define FRAME_ASCII_LEN   18    // ASCII 帧数据长度
#define FRAME_HEX_LEN     8     // HEX 数据帧长度
#define RX_BUF_SIZE       32    // 缓冲区长度
uint8_t rx_buf[RX_BUF_SIZE];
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

  HAL_UARTEx_ReceiveToIdle_IT(&huart1, rx_buf, RX_BUF_SIZE);
  
  while (1)
  {
    // 定时任务 - 更新传感器数据
    if(HAL_GetTick() - task_get_electrical_Meter_tick() >= ELECTRICALMETER_TASK_PERIOD_MS)
    {
      task_set_electrical_Meter_tick(HAL_GetTick());
      task_update_data_electrical_meter_command();
    }

    if(HAL_GetTick() - task_get_pipe_air_velocity_tick() >= PIPEAIRVELOCITY_TASK_PERIOD_MS)
    {
      task_set_pipe_air_velocity_tick(HAL_GetTick());
      task_update_data_pipe_air_velocity();
    }

    if(HAL_GetTick() - task_get_temperature_tick() >= TEMPERATURE_TASK_PERIOD_MS)
    {
      task_set_temperature_tick(HAL_GetTick());
      task_update_data_temperature();
    }

    if(HAL_GetTick() - task_get_humidity_tick() >= HUMIDITY_TASK_PERIOD_MS)
    {
      task_set_humidity_tick(HAL_GetTick());
      task_update_data_humidity();
    }

    if(HAL_GetTick() - task_get_device_software_reset_tick() >= DEVICE_SOFTWARE_RESET_TASK_PERIOD_MS)
    {
      task_set_device_software_reset_tick(HAL_GetTick());
      HAL_NVIC_SystemReset();
    }

    // 上位机sv设定值任务
    task_update_data_upper_computer_sv(0xffff, false);

    // 数据接收协议解析
    task_stream_service();
  }
}

// ASCII 转 HEX 单字节
static uint8_t ascii_to_hex(uint8_t c)
{
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return 0xFF;
}

// ASCII 转 HEX 一帧
static bool ascii_frame_to_hex(uint8_t *ascii_frame, uint16_t ascii_frame_len, uint8_t *hex_frame, uint16_t hex_frame_len)
{
  // ASCII 数据帧长度校验
  if (ascii_frame_len != FRAME_ASCII_LEN) return false;
  
  // ASCII 数据帧起始位校验
  if (ascii_frame[0] != '$' || ascii_frame[ascii_frame_len - 1] != '&') return false;
  
  // HEX 数据帧长度校验
  if (hex_frame_len < 8) return false;

  uint8_t idx = 0;

  for (uint8_t i = 1; i < ascii_frame_len - 1; i += 2)
  {
    int8_t high = ascii_to_hex(ascii_frame[i]);
    int8_t low = ascii_to_hex(ascii_frame[i + 1]);

    if (high < 0 || low < 0) return false;

    hex_frame[idx++] = (high << 4) | low;
  }

  return (idx == 8);
}

// MODBUS CRC16 计算
static uint16_t frame_crc16_modbus(const uint8_t *data, uint16_t len)
{
  uint16_t crc = 0xFFFF;

  for (uint16_t i = 0; i < len; i++)
  {
    crc ^= data[i];

    for (uint8_t j = 0; j < 8; j++)
    {
      if (crc & 0x0001)
      {
        crc = (crc >> 1) ^ 0xA001;
      }
      else
      {
        crc >>= 1;
      }
    }
  }

  return crc;
}

// CRC 校验函数
static bool check_frame_crc(uint8_t *bin, uint8_t len)
{
  // bin[0..5] 是数据，bin[6..7] 是 CRC
  uint16_t crc = frame_crc16_modbus(bin, len - 2);
  return (bin[len - 2] == (crc & 0xFF)) && (bin[len - 1] == (crc >> 8));
}

// 串口接收回调函数
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if (huart != &huart1) return;

  uint8_t hexFrame[8];

  do {
    if (!ascii_frame_to_hex(rx_buf, Size, hexFrame, sizeof(hexFrame))) break;

    // 包头校验
    if (hexFrame[0] != 0x60) break;

    // 功能码校验
    if (hexFrame[1] != 0x03) break;

    // 数据帧校验
    if (!check_frame_crc(hexFrame, sizeof(hexFrame))) break;

    uint16_t regAddr  = (hexFrame[2] << 8) | hexFrame[3];
    uint16_t paramData = (hexFrame[4] << 8) | hexFrame[5];

    // 指令分发
    switch (regAddr)
    {
    case 0x00B4:  // 电表 1 控制
      task_control_electrical_meter(ELECTRICAL_METER_DDS_DEV_NO_1, paramData);
      printf("%.*s", Size, rx_buf);
      break;

    case 0x00B5:  // 电表 2 控制
      task_control_electrical_meter(ELECTRICAL_METER_DDS_DEV_NO_2, paramData);
      printf("%.*s", Size, rx_buf);
      break;

    case 0x00B6:  // 设定温度控制器
      task_update_data_upper_computer_sv(paramData, true);
      printf("%.*s", Size, rx_buf);
      break;
    
    case 0x00B7:  // 获取传感器数据
      task_get_sensor_data();
      break;

    default:      // 指令异常
      printf("The command frame format is incorrect\n");
      break;
    }
  } while (0);

  HAL_UARTEx_ReceiveToIdle_IT(&huart1, rx_buf, RX_BUF_SIZE);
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
