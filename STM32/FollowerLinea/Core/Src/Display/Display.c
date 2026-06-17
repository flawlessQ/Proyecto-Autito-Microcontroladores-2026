#include "Display/Display.h"

#define SSD1306_WRITECOMMAND(cmd)   ssd1306_I2C_Write(SSD1306_I2C_ADDR, 0x00, (cmd))
#define ABS(x)  ((x) > 0 ? (x) : -(x))

typedef struct {
	uint16_t CurrentX;
	uint16_t CurrentY;
	uint8_t  Inverted;
	uint8_t  Initialized;
} SSD1306_t;

static SSD1306_t SSD1306;

#define SSD1306_RIGHT_HORIZONTAL_SCROLL              0x26
#define SSD1306_LEFT_HORIZONTAL_SCROLL               0x27
#define SSD1306_VERTICAL_AND_RIGHT_HORIZONTAL_SCROLL 0x29
#define SSD1306_VERTICAL_AND_LEFT_HORIZONTAL_SCROLL  0x2A
#define SSD1306_DEACTIVATE_SCROLL                    0x2E
#define SSD1306_ACTIVATE_SCROLL                      0x2F
#define SSD1306_SET_VERTICAL_SCROLL_AREA             0xA3
#define SSD1306_NORMALDISPLAY                        0xA6
#define SSD1306_INVERTDISPLAY                        0xA7

static e_system (*I2C_Master_Transmit)(uint16_t DevAddress, uint8_t reg, uint8_t *pData, uint16_t Size);
static e_system (*I2C_Master_Transmit_Blocking)(uint16_t DevAddress, uint8_t *pData, uint16_t Size, uint32_t Timeout);

uint8_t OLED_DMA_BUFFER[OLED_DMA_BUFFER_SIZE];

typedef enum { PAGE, DATA } e_state;

static struct {
	uint8_t  Ready_To_Refresh;
	uint8_t  Ready_DMA;
	uint8_t  Ready_MPU_data;
	uint8_t  Page;
	e_state  state;
	uint8_t  PageData[6];
} Update;

/* -------------------------------------------------------------------------- */

void Display_Set_I2C_Master_Transmit(
	e_system (*Master_Transmit)(uint16_t DevAddress, uint8_t reg, uint8_t *pData, uint16_t Size),
	e_system (*Master_Transmit_Blocking)(uint16_t DevAddress, uint8_t *pData, uint16_t Size, uint32_t Timeout))
{
	I2C_Master_Transmit          = Master_Transmit;
	I2C_Master_Transmit_Blocking = Master_Transmit_Blocking;
}

e_system Display_Init(void)
{
	uint8_t status = 0;

	status += SSD1306_WRITECOMMAND(0xAE);
	status += SSD1306_WRITECOMMAND(0x20);
	status += SSD1306_WRITECOMMAND(0x10);
	status += SSD1306_WRITECOMMAND(0xB0);
	status += SSD1306_WRITECOMMAND(0xC8);
	status += SSD1306_WRITECOMMAND(0x00);
	status += SSD1306_WRITECOMMAND(0x10);
	status += SSD1306_WRITECOMMAND(0x40);
	status += SSD1306_WRITECOMMAND(0x81);
	status += SSD1306_WRITECOMMAND(0xFF);
	status += SSD1306_WRITECOMMAND(0xA1);
	status += SSD1306_WRITECOMMAND(0xA6);
	status += SSD1306_WRITECOMMAND(0xA8);
	status += SSD1306_WRITECOMMAND(SSD1306_HEIGHT - 1);
	status += SSD1306_WRITECOMMAND(0xA4);
	status += SSD1306_WRITECOMMAND(0xD3);
	status += SSD1306_WRITECOMMAND(0x00);
	status += SSD1306_WRITECOMMAND(0xD5);
	status += SSD1306_WRITECOMMAND(0xF0);
	status += SSD1306_WRITECOMMAND(0xD9);
	status += SSD1306_WRITECOMMAND(0x22);
	status += SSD1306_WRITECOMMAND(0xDA);
	status += SSD1306_WRITECOMMAND(Display_COM_LR_REMAP << 5 | Display_COM_ALTERNATIVE_PIN_CONFIG << 4 | 0x02);
	status += SSD1306_WRITECOMMAND(0xDB);
	status += SSD1306_WRITECOMMAND(0x20);
	status += SSD1306_WRITECOMMAND(0x8D);
	status += SSD1306_WRITECOMMAND(0x14);
	status += SSD1306_WRITECOMMAND(0xAF);
	status += SSD1306_WRITECOMMAND(SSD1306_DEACTIVATE_SCROLL);

	Display_Fill(SSD1306_COLOR_BLACK);

	SSD1306.CurrentX   = 0;
	SSD1306.CurrentY   = 0;
	SSD1306.Initialized = 1;

	Update.state            = PAGE;
	Update.Page             = 0;
	Update.Ready_DMA        = FALSE;
	Update.Ready_MPU_data   = FALSE;
	Update.Ready_To_Refresh = FALSE;

	Update.PageData[0] = 0xB0 + Update.Page;
	Update.PageData[1] = 0x00;
	Update.PageData[2] = 0x10;

	return status;
}

e_system ssd1306_I2C_Write(uint8_t address, uint8_t reg, uint8_t data)
{
	uint8_t dt[2];
	dt[0] = reg;
	dt[1] = data;
	return I2C_Master_Transmit_Blocking(address, dt, 2, 10);
}

/* Tarea no-bloqueante: envía una página por llamada (IT).
   Llamar desde el loop principal. Requiere Display_I2C_DMA_Ready(TRUE) en el
   callback HAL_I2C_MasterTxCpltCallback y Display_I2C_Refresh_Ready(TRUE) para
   disparar una actualización completa. */
e_system Display_UpdateScreen_Task(void)
{
	if (Update.Ready_To_Refresh && Update.Ready_DMA && SSD1306.Initialized) {

		switch (Update.state) {
		case PAGE:
			Update.PageData[0] = 0xB0 + Update.Page;
			Update.PageData[1] = 0x00;
			Update.PageData[2] = 0x10;
			if (I2C_Master_Transmit(SSD1306_I2C_ADDR, 0x00, Update.PageData, 3) == SYS_OK) {
				Update.state    = DATA;
				Update.Ready_DMA = FALSE;
			} else {
				return SYS_ERROR;
			}
			break;

		case DATA:
			if (I2C_Master_Transmit(SSD1306_I2C_ADDR, 0x40,
			                        &OLED_DMA_BUFFER[SSD1306_WIDTH * Update.Page],
			                        SSD1306_WIDTH) == SYS_OK) {
				Update.Page++;
				Update.state    = PAGE;
				Update.Ready_DMA = FALSE;
			} else {
				return SYS_ERROR;
			}
			break;

		default:
			Update.Page = 8;
			break;
		}

		if (Update.Page > 7) {
			Update.Page             = 0;
			Update.Ready_To_Refresh = FALSE;
		}
	}
	return SYS_OK;
}

void Display_I2C_DMA_Ready(uint8_t val)
{
	Update.Ready_DMA = val;
}

void Display_I2C_Refresh_Ready(uint8_t val)
{
	Update.Ready_To_Refresh = val;
}

void SSD1306_ON(void)
{
	SSD1306_WRITECOMMAND(0x8D);
	SSD1306_WRITECOMMAND(0x14);
	SSD1306_WRITECOMMAND(0xAF);
}

void SSD1306_OFF(void)
{
	SSD1306_WRITECOMMAND(0x8D);
	SSD1306_WRITECOMMAND(0x10);
	SSD1306_WRITECOMMAND(0xAE);
}

void Display_SetCursor(uint8_t x, uint8_t y)
{
	SSD1306.CurrentX = x;
	SSD1306.CurrentY = y;
}

void Display_Fill(SSD1306_COLOR_t color)
{
	uint32_t i;
	for (i = 0; i < sizeof(OLED_DMA_BUFFER); i++)
		OLED_DMA_BUFFER[i] = (color == SSD1306_COLOR_BLACK) ? 0x00 : 0xFF;
}

void Display_Clear(void)
{
	Display_Fill(SSD1306_COLOR_BLACK);
}

void Display_DrawPixel(uint16_t x, uint16_t y, SSD1306_COLOR_t color)
{
	if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT)
		return;
	if (SSD1306.Inverted)
		color = (SSD1306_COLOR_t)!color;
	if (color == SSD1306_COLOR_WHITE)
		OLED_DMA_BUFFER[x + (y / 8) * SSD1306_WIDTH] |=  (1 << (y % 8));
	else
		OLED_DMA_BUFFER[x + (y / 8) * SSD1306_WIDTH] &= ~(1 << (y % 8));
}

char Display_WriteChar(char ch, FontDef_t Font, SSD1306_COLOR_t color)
{
	uint32_t i, b, j;
	if (SSD1306_WIDTH  <= (SSD1306.CurrentX + Font.FontWidth) ||
	    SSD1306_HEIGHT <= (SSD1306.CurrentY + Font.FontHeight))
		return 0;
	for (i = 0; i < Font.FontHeight; i++) {
		b = Font.data[(ch - 32) * Font.FontHeight + i];
		for (j = 0; j < Font.FontWidth; j++) {
			if ((b << j) & 0x8000)
				Display_DrawPixel(SSD1306.CurrentX + j, SSD1306.CurrentY + i, color);
			else
				Display_DrawPixel(SSD1306.CurrentX + j, SSD1306.CurrentY + i, (SSD1306_COLOR_t)!color);
		}
	}
	SSD1306.CurrentX += Font.FontWidth;
	return ch;
}

char Display_WriteString(const char* str, FontDef_t Font, SSD1306_COLOR_t color)
{
	while (*str) {
		if (Display_WriteChar(*str, Font, color) != *str)
			return *str;
		str++;
	}
	return *str;
}

void Display_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, SSD1306_COLOR_t c)
{
	int16_t dx, dy, i, tmp;
	if (x0 != x1 && y0 != y1)
		return;
	if (x0 >= SSD1306_WIDTH)  x0 = SSD1306_WIDTH  - 1;
	if (x1 >= SSD1306_WIDTH)  x1 = SSD1306_WIDTH  - 1;
	if (y0 >= SSD1306_HEIGHT) y0 = SSD1306_HEIGHT - 1;
	if (y1 >= SSD1306_HEIGHT) y1 = SSD1306_HEIGHT - 1;
	dx = (x0 < x1) ? (x1 - x0) : (x0 - x1);
	dy = (y0 < y1) ? (y1 - y0) : (y0 - y1);
	if (dx == 0) {
		if (y1 < y0) { tmp = y1; y1 = y0; y0 = tmp; }
		for (i = y0; i <= y1; i++) Display_DrawPixel(x0, i, c);
		return;
	}
	if (dy == 0) {
		if (x1 < x0) { tmp = x1; x1 = x0; x0 = tmp; }
		for (i = x0; i <= x1; i++) Display_DrawPixel(i, y0, c);
	}
}

void Display_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_COLOR_t c)
{
	if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;
	if ((x + w) >= SSD1306_WIDTH)  w = SSD1306_WIDTH  - x;
	if ((y + h) >= SSD1306_HEIGHT) h = SSD1306_HEIGHT - y;
	Display_DrawLine(x,     y,     x + w, y,     c);
	Display_DrawLine(x,     y + h, x + w, y + h, c);
	Display_DrawLine(x,     y,     x,     y + h, c);
	Display_DrawLine(x + w, y,     x + w, y + h, c);
}

void Display_DrawFilledRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, SSD1306_COLOR_t c)
{
	uint8_t i;
	if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;
	if ((x + w) >= SSD1306_WIDTH)  w = SSD1306_WIDTH  - x;
	if ((y + h) >= SSD1306_HEIGHT) h = SSD1306_HEIGHT - y;
	for (i = 0; i <= h; i++)
		Display_DrawLine(x, y + i, x + w, y + i, c);
}

void Display_DrawBitmap(int16_t x, int16_t y, const unsigned char* bitmap, int16_t w, int16_t h, uint16_t color)
{
	int16_t byteWidth = (w + 7) / 8;
	uint8_t byte = 0;
	for (int16_t j = 0; j < h; j++, y++) {
		for (int16_t i = 0; i < w; i++) {
			if (i & 7)
				byte <<= 1;
			else
				byte = (*(const unsigned char *)(&bitmap[j * byteWidth + i / 8]));
			if (byte & 0x80) Display_DrawPixel(x + i, y, color);
		}
	}
}

void Display_ShowBitmap(const unsigned char bitmap[])
{
	Display_Clear();
	Display_DrawBitmap(0, 0, bitmap, 128, 64, 1);
	Display_UpdateScreen_Task();
}

/* Escribe "Hola mundo" centrado y activa el refresco no-bloqueante.
   Llamar una vez después de Display_Init() y Display_I2C_DMA_Ready(TRUE). */
void Display_ShowHolaMundo(void)
{
	/* "Hola mundo" en Font_11x18: 10 chars × 11 px = 110 px → margen X = 9 px
	   Font_11x18 alto = 18 px, display alto = 64 px → margen Y = 23 px */
	Display_Fill(SSD1306_COLOR_BLACK);
	Display_SetCursor(9, 23);
	Display_WriteString("Hola mundo", Font_11x18, SSD1306_COLOR_WHITE);
	Display_I2C_Refresh_Ready(TRUE);
}
