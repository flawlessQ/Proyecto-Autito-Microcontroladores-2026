#ifndef DISPLAY_DISPLAY_H_
#define DISPLAY_DISPLAY_H_

/*
 * Librería SSD1306 (I2C) adaptada para STM32F1xx — hardware-agnostica y no-bloqueante.
 *
 * CÓMO ACTIVAR (cuando llegue el momento):
 *
 * 1. Habilitar I2C1 en CubeMX (PB6=SCL, PB7=SDA).
 *
 * 2. En main.c, agregar los wrappers de I2C y la inicialización:
 *
 *   #include "Display/Display.h"
 *
 *   static uint8_t display_it_buf[129];   // staging para la transferencia IT
 *
 *   static e_system My_I2C_IT(uint16_t addr, uint8_t reg, uint8_t *data, uint16_t size)
 *   {
 *       display_it_buf[0] = reg;
 *       memcpy(&display_it_buf[1], data, size);
 *       return (HAL_I2C_Master_Transmit_IT(&hi2c1, addr, display_it_buf, size + 1) == HAL_OK)
 *              ? SYS_OK : SYS_ERROR;
 *   }
 *
 *   static e_system My_I2C_Blocking(uint16_t addr, uint8_t *data, uint16_t size, uint32_t timeout)
 *   {
 *       return (HAL_I2C_Master_Transmit(&hi2c1, addr, data, size, timeout) == HAL_OK)
 *              ? SYS_OK : SYS_ERROR;
 *   }
 *
 *   // En el callback de I2C (stm32f1xx_it.c o main.c):
 *   void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c)
 *   {
 *       if (hi2c->Instance == I2C1)
 *           Display_I2C_DMA_Ready(TRUE);
 *   }
 *
 *   // En USER CODE BEGIN 2:
 *   Display_Set_I2C_Master_Transmit(My_I2C_IT, My_I2C_Blocking);
 *   Display_Init();
 *   Display_ShowHolaMundo();
 *   Display_I2C_DMA_Ready(TRUE);
 *
 *   // En el while(1) del main loop (dentro del bloque flag_1ms o similar):
 *   Display_UpdateScreen_Task();
 */

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <string.h>
#include "Display/fonts.h"

/* Tipos propios de la librería */
typedef enum { SYS_OK = 0, SYS_ERROR = 1 } e_system;

#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif

/* Configuración del display */
#ifndef SSD1306_I2C_ADDR
#define SSD1306_I2C_ADDR                    0x78
#endif
#ifndef SSD1306_WIDTH
#define SSD1306_WIDTH                       128
#endif
#ifndef SSD1306_HEIGHT
#define SSD1306_HEIGHT                      64
#endif
#ifndef Display_COM_LR_REMAP
#define Display_COM_LR_REMAP                0
#endif
#ifndef Display_COM_ALTERNATIVE_PIN_CONFIG
#define Display_COM_ALTERNATIVE_PIN_CONFIG  1
#endif

#define OLED_DMA_BUFFER_SIZE                1024

typedef enum {
	SSD1306_COLOR_BLACK = 0x00,
	SSD1306_COLOR_WHITE = 0x01
} SSD1306_COLOR_t;

/* ---------- Configuración de hardware (llamar antes de Display_Init) ---------- */

void Display_Set_I2C_Master_Transmit(
	e_system (*Master_Transmit)(uint16_t DevAddress, uint8_t reg, uint8_t *pData, uint16_t Size),
	e_system (*Master_Transmit_Blocking)(uint16_t DevAddress, uint8_t *pData, uint16_t Size, uint32_t Timeout));

/* ---------- Inicialización ---------- */

e_system Display_Init(void);

/* ---------- Callbacks de la capa IT (llamar desde los callbacks HAL) ---------- */

void Display_I2C_DMA_Ready(uint8_t val);      /* llamar desde HAL_I2C_MasterTxCpltCallback */
void Display_I2C_Refresh_Ready(uint8_t val);  /* llamar para disparar un refresco */

/* ---------- Tarea no-bloqueante (llamar desde el loop principal) ---------- */

e_system Display_UpdateScreen_Task(void);

/* ---------- Escritura de bajo nivel ---------- */

e_system ssd1306_I2C_Write(uint8_t address, uint8_t reg, uint8_t data);

/* ---------- Control de encendido ---------- */

void SSD1306_ON(void);
void SSD1306_OFF(void);

/* ---------- Operaciones sobre el buffer ---------- */

void Display_Fill(SSD1306_COLOR_t color);
void Display_Clear(void);
void Display_DrawPixel(uint16_t x, uint16_t y, SSD1306_COLOR_t color);
void Display_SetCursor(uint8_t x, uint8_t y);
char Display_WriteChar(char ch, FontDef_t Font, SSD1306_COLOR_t color);
char Display_WriteString(const char* str, FontDef_t Font, SSD1306_COLOR_t color);
void Display_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, SSD1306_COLOR_t c);
void Display_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_COLOR_t c);
void Display_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_COLOR_t c);
void Display_DrawBitmap(int16_t x, int16_t y, const unsigned char* bitmap, int16_t w, int16_t h, uint16_t color);
void Display_ShowBitmap(const unsigned char bitmap[]);

/* ---------- Demo lista para usar ---------- */

/* Escribe "Hola mundo" centrado y activa el refresco (no bloqueante). */
void Display_ShowHolaMundo(void);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_DISPLAY_H_ */
