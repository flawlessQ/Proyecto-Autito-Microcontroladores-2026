/*
 * ADC_handler.h
 *
 *  Created on: May 12, 2025
 *      Author: agust
 */

#ifndef INC_ADC_ADC_HANDLER_H_
#define INC_ADC_ADC_HANDLER_H_

#include <stdint.h>

#define ADC_LUT_SIZE			20
#define ADC_MEDIA_SIZE			4 //!< siempre multiplo de 2^n
#define ADC_NUM_SENSORS			9

/**
 * @brief Una vez convertidos todos los datos del ADC se ingresa a un filtro de media movil circular de "ADC_MEDIA_SIZE" buffers
 * @param rawData puntero al vector que contiene los datos recien salidos del ADC
 * @param filtredData puntero al vector que contiene los datos filtrados del ADC
 */
void ADC_Conversion_Cplt(uint16_t *rawData, uint16_t *filtredData);

void ADC_Linealization();

void Debug_PrintRawADC(uint16_t *rawData);

#endif /* INC_ADC_ADC_HANDLER_H_ */
