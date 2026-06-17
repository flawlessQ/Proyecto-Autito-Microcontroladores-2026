/*
 * protocol_handler.h
 *
 *  Created on: May 7, 2025
 *      Author:
 */

#ifndef INC_PROTOCOL_HANDLER_PROTOCOL_HANDLER_H_
#define INC_PROTOCOL_HANDLER_PROTOCOL_HANDLER_H_

#include <stdint.h>

#define RINGBUFFLENGTH      		256
#define MAXAUXBUFFER				30
#define POSID               		2
#define POSDATA             		5


typedef enum{
	    ACK			=				0x0D,		/**< Confirmación de recepción exitosa */
		NOCMD		=				0x1D,		/**< Comando inexistente o no reconocido */

		DEBUGER		=				0xDE,		/**< Mensaje para depuración */
		SYSERROR	= 				0xEE,		/**< Error de sistema */
		SYSWARNING	=				0xEF,		/**< Aviso de sistema */

	    GETALIVE	=				0xF0,		/**< Solicitud de verificación de conexión (keep-alive) */
	    FIRMWARE	=				0xF1,		/**< Solicitud de versión de firmware */

		SETPID		=				0xC0,		/**< Seteo de variables de PID */

		USERTEXT	=				0xB1,		/**< Mensaje de texto definido por el usuario */
		USERNUMBER	= 				0xB2,		/**< Número definido por el usuario */

		ADCSINGLE	=				0xA0,		/**< Lectura de un valor ADC único */
		ADCBLOCK	=				0xA1,		/**< Lectura de un bloque de valores ADC */
		SETMOTOR	=				0xA2,		/**< Comando para control de motor */
		GET_ENCODER	=				0xA3,		/**< Solicitud de lectura de encoder */
		MPUBLOCK	=				0xA4,
		MPUOFFSET	=				0xA5
	}_eID;


/**
 * @brief Enumeración de la MEF para decodificar el protocolo
 *
 */
typedef enum{
    START= 		0,
    HEADER_1=	1,
    HEADER_2=	2,
    HEADER_3=	3,
    NBYTES=		4,
    TOKEN=		5,
    PAYLOAD=	6
}e_protocolo;

typedef struct{
	uint8_t read;
	uint8_t write;
	uint8_t buffer[RINGBUFFLENGTH];
}s_bus;

/**
 * @brief Estructura de datos para cualquier comunicación UART
 *
 */
typedef struct Datos_UART{
    uint8_t timeOut;         						//!< TiemOut para reiniciar la máquina si se interrumpe la comunicación
    uint8_t indexStart;      						//!< Indice para saber en que parte del buffer circular arranca el ID
    s_bus Tx;
    s_bus Rx;
    uint8_t checksumRx;       						//!< Cheksumm RX
    void (*dataDecoder)(struct Datos_UART *selfDD);	//!< Puntero a función donde se trabajan los datos ingresados
    void (*dataWriter)(struct Datos_UART *selfDW);	//!< Puntero a función donde se escribe el buffer en la salida
    uint8_t auxBuffer[MAXAUXBUFFER];
    e_protocolo protocolState;						//!< Indicador de estado del protocolo
    uint8_t isESP01;								//!< Indicador de si es una comunicación directa o hay una ESP de por medio.
}s_commData;

/**
 * @brief Funcion llamada para inicializar un sistema de comunicación
 * @param huart: Puntero al handler uart configurado por el usuario (para comunicar)
 * @param decodeData(): Puntero a funcion la cual se llamará cada vez que se reciba un dato reconocido.
 * @param comm: Puntero a la estructura de comunicación que se asociará a ese UART
 */
void comm_init(s_commData* comm, void (*dataD)(s_commData *comm), void (*dataW)(s_commData *comm));

void comm_task(s_commData* comm);

void decodeProtocol(s_commData *datosCom);

void comm_sendCMD(s_commData *datosCom, _eID cmd, uint8_t *str, uint8_t len);

#endif /* INC_PROTOCOL_HANDLER_PROTOCOL_HANDLER_H_ */
