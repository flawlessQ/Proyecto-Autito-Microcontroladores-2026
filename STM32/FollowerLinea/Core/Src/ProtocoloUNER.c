/*
 * ProtocoloUNER.c
 */

#include "ProtocoloUNER.h"
#include "stm32f1xx_hal.h"

extern UART_HandleTypeDef huart1;


uint8_t bufRX[BUFRXSIZE];
uint8_t bufTX[BUFTXSIZE];
uint8_t Payload[32];

static uint8_t          tx_it_buf[BUFTXSIZE];
static volatile uint8_t tx_busy = 0;

_sRx srx;
_sTx stx;

void Protocolo_Init(void) {
	srx.rBuf.buf = bufRX;
	srx.rBuf.size = BUFRXSIZE;
	srx.rBuf.iw = 0;
	srx.rBuf.ir = 0;
	srx.hdrstate = 0;
	srx.timeout = 0;
	srx.nBytes = 0;
	srx.cks = 0;

	stx.rBuf.buf = bufTX;
	stx.rBuf.size = BUFTXSIZE;
	stx.rBuf.iw = 0;
	stx.rBuf.ir = 0;
}

void DecodeHdr(void){
	static uint8_t k = 0;
	static uint8_t nBytesTotal = 0;
	static uint8_t hdr[] = {'U', 'N', 'E', 'R', 0x00, ':'};
	uint8_t i = 0;

	i = srx.rBuf.iw;

	while(srx.rBuf.ir != i){
		switch(srx.hdrstate){
			case 0:
				if(srx.rBuf.buf[srx.rBuf.ir] == 'U'){
					srx.hdrstate = 1;
					srx.timeout = 20;
					k = 0;
				}
				break;

			case 1:
				if(srx.rBuf.buf[srx.rBuf.ir] == 'N'){
					srx.hdrstate = 2;
					srx.timeout = 20;
				}else if(srx.rBuf.buf[srx.rBuf.ir] == 'U'){
					srx.hdrstate = 0;
					srx.timeout = 20;
					k = 0;
				}
				break;

			case 2:
				if(srx.rBuf.buf[srx.rBuf.ir] == 'E'){
					srx.hdrstate = 3;
					srx.timeout = 20;
				}else if(srx.rBuf.buf[srx.rBuf.ir] == 'U'){
					srx.hdrstate = 0;
					srx.timeout = 20;
					k = 0;
				}
				break;

			case 3:
				if(srx.rBuf.buf[srx.rBuf.ir] == 'R'){
					srx.hdrstate = 4;
					srx.timeout = 20;
				}else if(srx.rBuf.buf[srx.rBuf.ir] == 'U'){
					srx.hdrstate = 0;
					srx.timeout = 20;
					k = 0;
				}
				break;

			case 4:
				srx.nBytes = srx.rBuf.buf[srx.rBuf.ir];
				nBytesTotal = srx.nBytes - 1;   /* payload sin checksum */
				srx.hdrstate = 5;
				srx.cks = 'U' ^ 'N' ^ 'E' ^ 'R' ^ srx.nBytes ^ ':';
				break;

			case 5:
				if(srx.rBuf.buf[srx.rBuf.ir] == hdr[srx.hdrstate]){
					srx.hdrstate++;
				}else{
					srx.rBuf.ir--;
					srx.timeout = 0;
					srx.hdrstate = 0;
					k = 0;
				}
				break;

			case 6:
				srx.nBytes--;

				if(!srx.nBytes){
					srx.timeout = 0;
					srx.hdrstate = 0;

					if(srx.cks == srx.rBuf.buf[srx.rBuf.ir]){
						DecodeCMD(Payload, nBytesTotal);
					}else{
						PutStrOnTX("ERROR CKS SOME CMD\r\n");
					}
					k = 0;
				}else{
					Payload[k] = srx.rBuf.buf[srx.rBuf.ir];
					k++;
					srx.cks ^= srx.rBuf.buf[srx.rBuf.ir];
				}
				break;

			default:
				srx.hdrstate = 0;
				k = 0;
				break;
		}

		srx.rBuf.ir++;
		srx.rBuf.ir &= (srx.rBuf.size - 1);
	}
}

void PutStrOnTX(const char *str) {
	uint8_t i = 0;

	while(str[i]){
		stx.rBuf.buf[stx.rBuf.iw++] = str[i++];
		stx.rBuf.iw &= (stx.rBuf.size - 1);
	}
}

void TX_PutByte(uint8_t dato)
{
	stx.rBuf.buf[stx.rBuf.iw++] = dato;
	stx.rBuf.iw &= (stx.rBuf.size - 1);
}

void Protocolo_TxTask(void)
{
	uint8_t count = 0;

	if (tx_busy)
		return;

	while (stx.rBuf.ir != stx.rBuf.iw) {
		tx_it_buf[count++] = stx.rBuf.buf[stx.rBuf.ir++];
		stx.rBuf.ir &= (stx.rBuf.size - 1);
	}

	if (count > 0) {
		tx_busy = 1;
		HAL_UART_Transmit_IT(&huart1, tx_it_buf, count);
	}
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART1)
		tx_busy = 0;
}

void Protocolo_SendFrame(uint8_t *payload, uint8_t payload_len)
{
	uint8_t i;
	uint8_t nBytes;
	uint8_t cks;

	nBytes = payload_len + 1;  /* payload + checksum */
	cks = 'U' ^ 'N' ^ 'E' ^ 'R' ^ nBytes ^ ':';

	TX_PutByte('U');
	TX_PutByte('N');
	TX_PutByte('E');
	TX_PutByte('R');
	TX_PutByte(nBytes);
	TX_PutByte(':');

	for(i = 0; i < payload_len; i++){
		TX_PutByte(payload[i]);
		cks ^= payload[i];
	}

	TX_PutByte(cks);
}
