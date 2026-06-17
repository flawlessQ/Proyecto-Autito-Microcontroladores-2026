/*
 * ProtocoloUNER.h
 */

#ifndef PROTOCOLO_H_
#define PROTOCOLO_H_

#include <stdint.h>

#define BUFRXSIZE 128
#define BUFTXSIZE 128

typedef struct {
	uint8_t *buf;
	volatile uint8_t iw;
	volatile uint8_t ir;
	uint8_t size;
} _sRingBuf;

typedef struct {
	_sRingBuf rBuf;
	uint8_t timeout;
	uint8_t hdrstate;
	uint8_t nBytes;
	uint8_t cks;
} _sRx;

typedef struct {
	_sRingBuf rBuf;
} _sTx;

/* Inicialización del protocolo */
void Protocolo_Init(void);

/* Atiende y decodifica el encabezado UNER */
void DecodeHdr(void);

/* Mete un string en el buffer TX */
void PutStrOnTX(const char *str);

/* Esta función la implementa tu aplicación */
void DecodeCMD(uint8_t *payload, uint8_t nBytes);
/* Esta funcion es para enviar comandos por el protocolo */
void Protocolo_SendFrame(uint8_t *payload, uint8_t len);

/* Drena el buffer TX hacia UART */
void Protocolo_TxTask(void);

extern _sRx srx;
extern _sTx stx;

#endif
