/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f1xx_it.c
  * @brief   Interrupt Service Routines.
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
#include "stm32f1xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart3;
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M3 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
   while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Prefetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
  /* USER CODE BEGIN SysTick_IRQn 1 */

  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32F1xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f1xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles USART1 global interrupt.
  */

void USART1_IRQHandler()
{
  HAL_UART_IRQHandler(&huart1);
}

void USART3_IRQHandler(void)
{
  static stream_frame_describe_t frame = {
    .frame_start = 0,
    .frame_len = 0,
  };

  uint32_t sr = USART3->SR;

  if (sr & USART_SR_TXE) {
    uint8_t byte;

    if (usart3_bus.sent_count >= usart3_bus.current_frame.frame_len) {
      __HAL_UART_DISABLE_IT(usart3_bus.huart, UART_IT_TXE);
      __HAL_UART_ENABLE_IT(usart3_bus.huart, UART_IT_TC);
      return;
    }

    stream_ring_queue_pop(usart3_bus.tx_buf_q, &byte);
    usart3_bus.huart->Instance->DR = byte;
    usart3_bus.sent_count++;
  }

  if (sr & USART_SR_TC) {
    __HAL_UART_DISABLE_IT(usart3_bus.huart, UART_IT_TC);

    if (usart3_bus.is_rs485) {
      RS485_DE_RX();
      usart3_bus.bus_state = STREAM_RS485_BUS_STATE_WAIT_REPLY;
      usart3_bus.wait_resp_tick = HAL_GetTick();
    } else {
      usart3_bus.bus_state = STREAM_RS485_BUS_STATE_IDLE;
    }
  }

  if (sr & USART_SR_RXNE) {
    uint8_t byte = USART3->DR;
    if (usart3_bus.bus_state == STREAM_RS485_BUS_STATE_WAIT_REPLY) {
      usart3_bus.bus_state = STREAM_RS485_BUS_STATE_RX;
    }
    // 数据入队
    stream_ring_queue_push(&usart3_rx_buf_queue_handle, &byte);
    // 记录帧长
    frame.frame_len++;
  }

  if (sr & USART_SR_IDLE) {
    __HAL_UART_CLEAR_IDLEFLAG(usart3_bus.huart);

    if (usart3_bus.bus_state == STREAM_RS485_BUS_STATE_RX) {
        usart3_bus.bus_state = STREAM_RS485_BUS_STATE_IDLE;
    }

    if (frame.frame_len > 0) {    // 有效帧
      // 计算帧头位置
      frame.frame_start = (*usart3_rx_buf_queue_handle.tail + usart3_rx_buf_queue_handle.capacity - frame.frame_len) % usart3_rx_buf_queue_handle.capacity;
      // 数据帧入队
      stream_ring_queue_push(&usart3_rx_frame_queue_handle, &frame);
      // 状态清零
      frame.frame_len = 0;
    }
  }
}


/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
