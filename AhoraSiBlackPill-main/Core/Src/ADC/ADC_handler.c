/*
 * ADC_handler.c
 *
 *  Created on: May 12, 2025
 *      Author: agust
 */
#include "ADC/ADC_handler.h"
#include "usbd_cdc_if.h"

//static const uint16_t LUT_For_Linealization[ADC_NUM_SENSORS][ADC_LUT_SIZE];

static uint16_t mediaBuffer[ADC_MEDIA_SIZE][ADC_NUM_SENSORS] = {0};
static uint16_t sumData[ADC_NUM_SENSORS]= {0};
static uint8_t adcIndex  = 0;

void ADC_Conversion_Cplt(uint16_t *rawData, uint16_t *filtredData){
	//Debug_PrintRawADC(rawData);
	for(uint8_t channel=0; channel<ADC_NUM_SENSORS; channel++){
		sumData[channel] 			-= 	mediaBuffer[adcIndex][channel];
		sumData[channel] 			+= 	rawData[channel];
		mediaBuffer[adcIndex][channel] = 	rawData[channel];
		filtredData[channel] 		= 	sumData[channel] / ADC_MEDIA_SIZE;
	}
	adcIndex++;
	adcIndex &= (ADC_MEDIA_SIZE - 1);
}

void ADC_Linealization(){

}

void Debug_PrintRawADC(uint16_t *rawData) {
    char msg[128];
    int len = 0;

    len += snprintf(msg + len, sizeof(msg) - len, "RAW: ");
    for (int i = 0; i < ADC_NUM_SENSORS; i++) {
        len += snprintf(msg + len, sizeof(msg) - len, "%u ", rawData[i]);
    }
    len += snprintf(msg + len, sizeof(msg) - len, "\r\n");

    CDC_Transmit_FS((uint8_t*)msg, len);
}
