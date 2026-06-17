/*
 * utilities.h
 *
 *  Created on: May 12, 2025
 *      Author: Agustín Alejandro Mayer
 */

#ifndef INC_UTILITIES_H_
#define INC_UTILITIES_H_

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif


/**
 * @brief Estados del sistema utilizados como valores de retorno.
 */
typedef enum {
    SYS_OK      = 0x00,   /*!< Operación exitosa */
    SYS_ERROR   = 0x01,   /*!< Error genérico */
    SYS_BUSY    = 0x02,   /*!< Periférico ocupado (ej. DMA aún en uso) */
    SYS_TIMEOUT = 0x0A    /*!< Timeout (representa 10 ms) */
} e_system;

typedef union{
	struct{
		unsigned char b0: 1;
		unsigned char b1: 1;
		unsigned char b2: 1;
		unsigned char b3: 1;
		unsigned char b4: 1;
		unsigned char b5: 1;
		unsigned char b6: 1;
		unsigned char b7: 1;
	}bit;
	struct{
		unsigned char L: 4;
		unsigned char H: 4;
	}nibble;
	unsigned char byte;
}u_flag;

typedef union{
	float f;
	int i32;
	unsigned int ui32;
	short i16[2];
	unsigned short ui16[2];
	char i8[4];
	unsigned char ui8[4];
}u_conv;

#endif /* INC_UTILITIES_H_ */
