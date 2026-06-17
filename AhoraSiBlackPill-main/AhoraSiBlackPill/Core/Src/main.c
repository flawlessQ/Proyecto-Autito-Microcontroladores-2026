/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usbd_cdc_if.h"
#include "Protocol_Handler/protocol_handler.h"
#include "ADC/ADC_handler.h"
#include "Debouncer/debouncer.h"
#include "utilities.h"
#include "Display/fonts.h"
#include "Motores/encoder.h"
#include "Motores/motors.h"
#include "MPU/MPU6050.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RXBUF					data->Rx.buffer
#define RXCMD					data->indexStart+POSID
#define SSD1315_ADDRESS			(0x3C << 1)// Esto da 0x78
#define PWM_MAX					59999



/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

I2C_HandleTypeDef hi2c1;
DMA_HandleTypeDef hdma_i2c1_rx;
DMA_HandleTypeDef hdma_i2c1_tx;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim4;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */




uint8_t hb_counter 	= 0;
uint8_t is10ms 		= 	40;
uint8_t is100ms 	= 	10;
uint8_t is20ms 		= 	2;
uint8_t is1S		=	100;
u_conv decom;

uint8_t key;

MPU6050_Driver_t mpu6050_hw;

extern float ax_real, ay_real, az_real;
extern float gx_real, gy_real, gz_real;
static void (*dma_callback_ptr)(void) = NULL;
static volatile uint8_t i2c_busy = 0;

struct{
	uint16_t raw[ADC_NUM_SENSORS];
	uint16_t value[ADC_NUM_SENSORS];
}Analog;

struct USB_DATA{
	s_commData data;
	uint8_t bytesToTx;
	uint8_t bytesToRx;
}USB;

s_motor RigthMotor, LeftMotor;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_TIM1_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM3_Init(void);
static void MX_TIM4_Init(void);
/* USER CODE BEGIN PFP */

int32_t SSD1315_I2C_Write(void *handle, uint16_t reg, uint8_t *pData, uint16_t Length);
uint8_t SSD1315_I2C_IsDeviceReady(uint8_t Addr, uint32_t Trials);
uint8_t CDC_Transmit_FS(uint8_t* Buf, uint16_t Len);




void init_display(void);
/**
 * @brief Esta funcion se llama automaticamente desde la librería "Protocol_Handler" SI read != write en el buffer TX
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc);
/**
 * @brief esta funcion se llama desde la librería "protocol_handler" y
 * envía un bloque de datos a la librería USB
 * @param data puntero a la estructura de datos de comunicación
 */
void writeOn_USB(s_commData *data);
/**
* @brief esta funcion se llama desde la librería "protocol_handler" y
* ejecuta una acción según el comando decodificado
* @param data puntero a la estructura de datos de comunicación
*/
void decodeOn_USB(s_commData *data);
/**
 * @brief esta funcion se llama desde la librería USB y
 * envía un bloque de datos a la librería "protocol_handler"
 * @param buff recibe un puntero al buffer de datos recibidos
 * @param len tamaño del buffer
 */
void dataRxOn_USB(uint8_t *buff, uint32_t len);
/**
 * @brief funcion para abstraer la librería "debouncer" del hardware
 */
uint8_t KEY_Read_Value();

void onKeyChangeState(e_Estados value);

int mpu6050_write_dma(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void));

int mpu6050_read_dma(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void));

void ConfigPWM();

void MPU_Task();




/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
uint8_t KEY_Read_Value(){
	return (uint8_t)HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if(htim->Instance == TIM1){
		HAL_ADC_Start_DMA(&hadc1, (uint32_t*)&Analog.raw, 9);
		if(is10ms)
			is10ms--;
	}
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc){
	ADC_Conversion_Cplt(Analog.raw, Analog.value);
}

void writeOn_USB(s_commData *data){
	if(USB.data.Tx.write > USB.data.Tx.read){
		USB.bytesToTx = USB.data.Tx.write - USB.data.Tx.read;
	}else{
		USB.bytesToTx = RINGBUFFLENGTH - USB.data.Tx.read;
	}
	if(CDC_Transmit_FS(&USB.data.Tx.buffer[USB.data.Tx.read], USB.bytesToTx) == USBD_OK){
		USB.data.Tx.read += USB.bytesToTx;
	}
}

void dataRxOn_USB(uint8_t *buff, uint32_t len){
	if(buff != NULL){
		if((USB.data.Rx.write + len) <= RINGBUFFLENGTH){
			memcpy(&USB.data.Rx.buffer[USB.data.Rx.write], buff, len);
			USB.data.Rx.write += len;
		}else{
			USB.bytesToRx = RINGBUFFLENGTH - USB.data.Rx.write;
			memcpy(&USB.data.Rx.buffer[USB.data.Rx.write], buff, USB.bytesToRx);
			USB.data.Rx.write += USB.bytesToRx;
			memcpy(&USB.data.Rx.buffer[USB.data.Rx.write], &buff[USB.bytesToRx+1], (len - USB.bytesToRx));
			USB.data.Rx.write += (len - USB.bytesToRx);
		}
	}
}
//PAJERO DE RE MIERDA ESCRIBI ACA
void decodeOn_USB(s_commData *data){
	switch(RXBUF[RXCMD]){
	case GETALIVE:
		data->auxBuffer[0] = ACK;
		comm_sendCMD(data, GETALIVE, &data->auxBuffer[0], 1);
		break;
	case FIRMWARE:
		break;
	case USERTEXT:
		break;
	case ADCSINGLE:
		comm_sendCMD(data, USERTEXT, (uint8_t*)"HOLA", 4);
		if(RXBUF[RXCMD + 1] <= 8 && RXBUF[RXCMD + 1] >= 0){
			decom.ui16[0] = Analog.value[RXBUF[RXCMD + 1]];
			data->auxBuffer[0] = RXBUF[RXCMD + 1];
			data->auxBuffer[1] = decom.ui8[0];
			data->auxBuffer[2] = decom.ui8[1];
			comm_sendCMD(data, ADCSINGLE, &data->auxBuffer[0], 3);
		}
		break;
	case DEBUGER:

		break;
	default:
		comm_sendCMD(data, USERTEXT, (uint8_t*)"CMD no reconocido", 17);
		break;
	}
}

void onKeyChangeState(e_Estados value){
	if(value == FALLING){
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, 0);
		//comm_sendCMD(&USB.data, USERTEXT, (uint8_t*)"NIGGER!!!", 9);
	}else{
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, 1);
	}
}

void TASK_10ms(){
	is100ms--;
	if(!is100ms){
		//HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
		is100ms = 10;
	}
	is20ms--;
	if(!is20ms){
		is20ms = 2;
		MPU_Task();
	}

	is1S--;
    if (!is1S) {
        is1S = 100;

        char usb_buf[256];
        int len = snprintf(usb_buf, sizeof(usb_buf), "ACCEL: %d %d %d | GYRO: %d %d %d\r\n",mpu6050_hw.ax_real, mpu6050_hw.ay_real, mpu6050_hw.az_real, mpu6050_hw.gx_real, mpu6050_hw.gy_real, mpu6050_hw.gz_real);
        CDC_Transmit_FS((uint8_t*)usb_buf, len);
    }
	Debouncer_Task();
}

void ConfigPWM(){
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2); // PB5
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1); // PB6
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2); // PB7

}

void Motor_setPWM_Right(e_direction dir, uint16_t dCycle) {
    RigthMotor.direction = dir;  // actualizar estado

    switch (RigthMotor.direction) {
        case FORWARD:
            __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, dCycle);
            __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, 0);
            break;
        case BACKWARD:
            __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, 0);
            __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, dCycle);
            break;
        case BRAKE:
            __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, dCycle);
            __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, dCycle);
            break;
        case FREE_WHEEL:
        default:
            __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, 0);
            __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_2, 0);
            break;
    }
}

void Motor_setPWM_Left(e_direction dir, uint16_t dCycle) {
    LeftMotor.direction = dir;

    switch (dir) {
        case FORWARD:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, dCycle); // PB4
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);      // PB5
            break;
        case BACKWARD:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, dCycle);
            break;
        case BRAKE:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, dCycle);
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, dCycle);
            break;
        case FREE_WHEEL:
        default:
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);
            break;
    }
}

int mpu6050_write_dma(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void)) {
    dma_callback_ptr = callback;
    CDC_Transmit_FS((uint8_t*)"DMA START\r\n", 11);
    return HAL_I2C_Mem_Write(&hi2c1, dev, reg, I2C_MEMADD_SIZE_8BIT, data, len, 10);
}

int mpu6050_read_dma(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void)) {
    dma_callback_ptr = callback;

    return HAL_I2C_Mem_Read_DMA(&hi2c1, MPU6050_ADDR, ACCEL_XOUT_H_REG, 1, mpu6050_hw.ReadBuff, 14);
}


void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c) {
    /*if (dma_callback_ptr != NULL && hi2c == &hi2c1) {
        dma_callback_ptr();
        dma_callback_ptr = NULL;
    }*/
	//CDC_Transmit_FS((uint8_t*)"DMA Finish\r\n", 11);
}

void MPU_Task(){
	HAL_I2C_Mem_Read_DMA(&hi2c1, MPU6050_ADDR, ACCEL_XOUT_H_REG, 1, mpu6050_hw.ReadBuff, 14);
	MPU6050_Read(mpu6050_hw.ReadBuff, 14, &mpu6050_hw);
	MPU6050_Conver(&mpu6050_hw);
}




void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c == &hi2c1) {
        i2c_busy = 0;
    }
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

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();
  MX_USB_DEVICE_Init();
  MX_TIM1_Init();
  MX_I2C1_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_Base_Start_IT(&htim1);
  comm_init(&USB.data, &decodeOn_USB, &writeOn_USB);
  CDC_Attach_Rx(&dataRxOn_USB);
  Debounce_Init();
  key = Debounce_Add(&KEY_Read_Value, &onKeyChangeState);

  ConfigPWM();
  Motor_Init(&LeftMotor, Motor_setPWM_Left, PWM_MAX);
  Motor_Init(&RigthMotor, Motor_setPWM_Right, PWM_MAX);

  MPU6050_Init(&mpu6050_write_dma, &mpu6050_read_dma, &mpu6050_hw);
  MPU6050_CalibInit(&mpu6050_hw);
  //Llamado de calibracion de offset
  for(int i =0; i < CALIB_SAMPLE; i++){
		HAL_I2C_Mem_Read_DMA(&hi2c1, MPU6050_ADDR, ACCEL_XOUT_H_REG, 1, mpu6050_hw.ReadBuff, 14);
		MPU6050_Read(mpu6050_hw.ReadBuff, 14, &mpu6050_hw);
		MPU6050_CalibSetp(&mpu6050_hw);
		HAL_Delay(5);
  }
  MPU6050_CalibFinish(&mpu6050_hw);



//  Motor_SetSpeed(&LeftMotor,100);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  /* USER TASK */
	comm_task(&USB.data);
	  /* END USER TASK */
	Motor_SetSpeed(&LeftMotor,-100);
	Motor_SetSpeed(&RigthMotor,-100);
	if(!is10ms){
		is10ms = 40;
		TASK_10ms();

		// Heartbeat cada 500 ms (10ms * 50)
		hb_counter++;
		if(hb_counter >= 50){
			hb_counter = 0;
			HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
		}
	}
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
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 192;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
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

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 8;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_56CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_3;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = 4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_5;
  sConfig.Rank = 5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_8;
  sConfig.Rank = 6;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_7;
  sConfig.Rank = 7;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_8;
  sConfig.Rank = 8;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 400000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 1;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 23999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_OC_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_TIMING;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_OC_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 15;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 59999;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 15;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 59999;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */
  HAL_TIM_MspPostInit(&htim4);

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream0_IRQn);
  /* DMA1_Stream1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream1_IRQn);
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : LED1_Pin */
  GPIO_InitStruct.Pin = LED1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : KEY_Pin */
  GPIO_InitStruct.Pin = KEY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(KEY_GPIO_Port, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */

/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
