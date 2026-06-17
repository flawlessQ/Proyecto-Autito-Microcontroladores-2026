#ifndef DISPLAY_FONTS_H
#define DISPLAY_FONTS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <string.h>
#include <stdint.h>

typedef struct {
	uint8_t FontWidth;
	uint8_t FontHeight;
	const uint16_t *data;
} FontDef_t;

typedef struct {
	uint16_t Length;
	uint16_t Height;
} FONTS_SIZE_t;

extern FontDef_t Font_7x10;
extern FontDef_t Font_11x18;
extern FontDef_t Font_16x26;

char* FONTS_GetStringSize(char* str, FONTS_SIZE_t* SizeStruct, FontDef_t* Font);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_FONTS_H */
