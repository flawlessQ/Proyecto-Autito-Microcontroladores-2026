/*
 * MPU6050.c
 * Librería para el sensor MPU6050 (acelerómetro + giroscopio)
 * Usa comunicación I2C (en este caso con hi2c1)
 * Escala las lecturas a valores físicos en m/s² y °/s usando enteros (fixed-point)
 *
 * Autor: Morel Penco Lautaro
 * Fecha: Mayo 2025
 */

#include "MPU/MPU6050.h"
#include "usbd_cdc_if.h"
#include "main.h"
#include <stdlib.h>


/**
 * @brief Arreglo temporal que contiene los valores crudos corregidos (offset)
 * de acelerómetro y giroscopio: [ax, ay, az, gx, gy, gz].
 */
int16_t rawData[6];

/**
 * @brief Arreglo de punteros a buffers circulares individuales por eje.
 *
 * Cada puntero apunta al buffer correspondiente de media móvil para: ax, ay, az, gx, gy, gz.
 * Se usa para actualizar valores en el índice actual.
 */
int16_t *mediaBuffer[6];

/**
 * @brief Arreglo de punteros a sumatorias acumuladas para cada eje.
 *
 * Se utiliza para mantener la suma actualizada de las muestras en cada eje
 * y permitir un filtro de media móvil eficiente (O(1)).
 */
int32_t *sumData[6];


/**
 * @brief Estados posibles del sensor MPU6050 en la lógica de lectura.
 */
typedef enum {
    MPU6050_STATE_IDLE,           /**< Estado inactivo o sin operación en curso */
    MPU6050_STATE_READING_ACCEL, /**< Estado actual: leyendo datos de acelerómetro */
    MPU6050_STATE_READING_GYRO   /**< Estado actual: leyendo datos de giroscopio */
} MPU6050_State_t;

/**
 * @brief Variable global que indica el estado actual del sensor MPU6050.
 *
 * Es utilizada para controlar el flujo de lectura asíncrona mediante DMA.
 */
static MPU6050_State_t mpu_state = MPU6050_STATE_IDLE;


void MPU6050_Init(int (*mpu6050_i2c_write_dma_ta)(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void)),
		int (*mpu6050_i2c_read_dma_ta)(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void)), MPU6050_Driver_t *mpu6050_hw){
    uint8_t data = 0x00;

    mpu6050_hw->escribir_i2c_dma = mpu6050_i2c_write_dma_ta;
    mpu6050_hw->leer_i2c_dma = mpu6050_i2c_write_dma_ta;


    mpu6050_hw->escribir_i2c_dma(MPU6050_ADDR, PWR_MGMT_1_REG, &data, 1, NULL);
    mpu6050_hw->escribir_i2c_dma(MPU6050_ADDR, SMPLRT_DIV_REG, &data, 1, NULL);
    mpu6050_hw->escribir_i2c_dma(MPU6050_ADDR, ACCEL_CONFIG_REG, &data, 1, NULL);
    mpu6050_hw->escribir_i2c_dma(MPU6050_ADDR, GYRO_CONFIG_REG, &data, 1, NULL);
    mpu6050_hw->escribir_i2c_dma(MPU6050_ADDR, CONFIG, &data, 1, NULL);


    CDC_Transmit_FS((uint8_t*)"ACCEL DONE\r\n", 12);  // 👈 DEBUG

    mpu_state = MPU6050_STATE_IDLE;
}


void MPU6050_Read(uint8_t *Buff, size_t size,MPU6050_Driver_t *mpu6050_hw){
	mpu6050_hw->decom.ui8[0] = Buff[0];
	mpu6050_hw->decom.ui8[1] = Buff[1];
	mpu6050_hw->ax 			 = mpu6050_hw->decom.i16[0];
	mpu6050_hw->decom.ui8[0] = Buff[2];
	mpu6050_hw->decom.ui8[1] = Buff[3];
	mpu6050_hw->ay 			 = mpu6050_hw->decom.i16[0];
	mpu6050_hw->decom.ui8[0] = Buff[4];
	mpu6050_hw->decom.ui8[1] = Buff[5];
	mpu6050_hw->az 			 = mpu6050_hw->decom.i16[0];
	mpu6050_hw->decom.ui8[0] = Buff[8];
	mpu6050_hw->decom.ui8[1] = Buff[9];
	mpu6050_hw->gx 			 = mpu6050_hw->decom.i16[0];
	mpu6050_hw->decom.ui8[0] = Buff[10];
	mpu6050_hw->decom.ui8[1] = Buff[11];
	mpu6050_hw->gy 			 = mpu6050_hw->decom.i16[0];
	mpu6050_hw->decom.ui8[0] = Buff[12];
	mpu6050_hw->decom.ui8[1] = Buff[13];
	mpu6050_hw->gz 			 = mpu6050_hw->decom.i16[0];
}

void MPU6050_Conver(MPU6050_Driver_t *mpu6050_hw){

    rawData[0] 		=  	mpu6050_hw->ax - mpu6050_hw->offset_ax;
	rawData[1]		=	mpu6050_hw->ay - mpu6050_hw->offset_ay;
	rawData[2]		=	mpu6050_hw->az - mpu6050_hw->offset_az;
	rawData[3]		=	mpu6050_hw->gx - mpu6050_hw->offset_gx;
	rawData[4]		=	mpu6050_hw->gy - mpu6050_hw->offset_gy;
	rawData[5]		=	mpu6050_hw->gz - mpu6050_hw->offset_gz;

	mediaBuffer[0]	=	mpu6050_hw->buf_ax;
	mediaBuffer[1]	=	mpu6050_hw->buf_ay;
	mediaBuffer[2]	=	mpu6050_hw->buf_az;
	mediaBuffer[3]	=	mpu6050_hw->buf_gx;
	mediaBuffer[4]	=	mpu6050_hw->buf_gy;
	mediaBuffer[5]	=	mpu6050_hw->buf_gz;


	sumData[0]		=	&mpu6050_hw->sum_ax;
	sumData[1]		=	&mpu6050_hw->sum_ay;
	sumData[2]		=	&mpu6050_hw->sum_az;
	sumData[3]		=	&mpu6050_hw->sum_gx;
	sumData[4]		=	&mpu6050_hw->sum_gy;
	sumData[5]		=	&mpu6050_hw->sum_gz;



    for (uint8_t i = 0; i < 6; i++) {
        *sumData[i] -= mediaBuffer[i][mpu6050_hw->buf_index];
        *sumData[i] += rawData[i];
        mediaBuffer[i][mpu6050_hw->buf_index] = rawData[i];
    }
    mpu6050_hw->buf_index = (mpu6050_hw->buf_index + 1) & (MPU_MEDIA_LEN - 1); //Reset buffer circular

    mpu6050_hw->ax_real = (mpu6050_hw->sum_ax / MPU_MEDIA_LEN / 16384.0f) * GRAVEDAD * MULTIPLICADORFLOAT;
    mpu6050_hw->ay_real = (mpu6050_hw->sum_ay / MPU_MEDIA_LEN / 16384.0f) * GRAVEDAD * MULTIPLICADORFLOAT;
    mpu6050_hw->az_real = (mpu6050_hw->sum_az / MPU_MEDIA_LEN / 16384.0f) * GRAVEDAD * MULTIPLICADORFLOAT;

    mpu6050_hw->gx_real = (mpu6050_hw->sum_gx / MPU_MEDIA_LEN / 131.0f) * MULTIPLICADORFLOAT;
    mpu6050_hw->gy_real = (mpu6050_hw->sum_gy / MPU_MEDIA_LEN / 131.0f) * MULTIPLICADORFLOAT;
    mpu6050_hw->gz_real = (mpu6050_hw->sum_gz / MPU_MEDIA_LEN / 131.0f) * MULTIPLICADORFLOAT;

}

void MPU6050_CalibInit(MPU6050_Driver_t *mpu6050_hw){
	mpu6050_hw -> calib_ax = 0;
	mpu6050_hw -> calib_ay = 0;
	mpu6050_hw -> calib_az = 0;
	mpu6050_hw -> calib_gx = 0;
	mpu6050_hw -> calib_gy = 0;
	mpu6050_hw -> calib_gz = 0;
}

void MPU6050_CalibSetp(MPU6050_Driver_t *mpu6050_hw){
	mpu6050_hw -> calib_ax += mpu6050_hw -> ax;
	mpu6050_hw -> calib_ay += mpu6050_hw -> ay;
	mpu6050_hw -> calib_az += mpu6050_hw -> az;
	mpu6050_hw -> calib_gx += mpu6050_hw -> gx;
	mpu6050_hw -> calib_gy += mpu6050_hw -> gy;
	mpu6050_hw -> calib_gz += mpu6050_hw -> gz;
}

void MPU6050_CalibFinish(MPU6050_Driver_t *mpu6050_hw){
	mpu6050_hw -> offset_ax = mpu6050_hw -> calib_ax / CALIB_SAMPLE;
	mpu6050_hw -> offset_ay = mpu6050_hw -> calib_ay / CALIB_SAMPLE;
	mpu6050_hw -> offset_az = (mpu6050_hw -> calib_az / CALIB_SAMPLE) - 16384;
	mpu6050_hw -> offset_gx = mpu6050_hw -> calib_gx / CALIB_SAMPLE;
	mpu6050_hw -> offset_gy = mpu6050_hw -> calib_gy / CALIB_SAMPLE;
	mpu6050_hw -> offset_gz = mpu6050_hw -> calib_gz / CALIB_SAMPLE;

}

