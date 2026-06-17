/*
 * MPU6050.h
 * -----------------------------------------------
 * Cabecera de la librería para el sensor MPU6050.
 * Define las direcciones de registro, offsets, escala fija,
 * y prototipos de funciones para lectura e inicialización.
 *
 * El MPU6050 es un sensor MEMS de 6 ejes (3 acelerómetro + 3 giroscopio),
 * que se comunica mediante el protocolo I2C.
 *
 * Autor: Morel Penco Lautaro
 * Fecha: Mayo 2025
 */

#include <stdint.h>  // Para usar tipos estándar como uint8_t, int16_t
#include <stddef.h>
#include "utilities.h"


#ifndef MPU6050_H_  // Evita inclusión múltiple
#define MPU6050_H_





// ------------------------------------------------------
// ➤ Direcciones de registros internos del MPU6050
// ------------------------------------------------------


#define MPU6050_ADDR         0xD0  // Dirección del dispositivo (con AD0 = 0 → 0x68 << 1 = 0xD0 para escritura)

#define WHO_AM_I_REG         0x75  // Registro de identidad (debe devolver 0x68)
#define PWR_MGMT_1_REG       0x6B  // Registro para salir del modo de bajo consumo
#define GYRO_CONFIG_REG      0x1B  // Registro de configuración del giroscopio
#define ACCEL_CONFIG_REG     0x1C  // Registro de configuración del acelerómetro
#define ACCEL_XOUT_H_REG     0x3B  // Dirección base de lectura del acelerómetro
#define GYRO_XOUT_H_REG      0x43  // Dirección base de lectura del giroscopio
#define SMPLRT_DIV_REG 		 0x19
#define CONFIG				 0x1A
#define MPU_MEDIA_LEN 		 30  // puede ir afuera del struct, como define global

// ------------------------------------------------------
// ➤ Offsets digitales para calibración (medidos en reposo)
// ------------------------------------------------------
// Se aplican para compensar el ruido o desvío de fábrica

#define	CALIB_SAMPLE	1000

// ------------------------------------------------------
// ➤ Parámetros de escala
// ------------------------------------------------------

// Gravedad terrestre en m/s²
#define GRAVEDAD            9.81

// Factor de multiplicación para convertir a escala fija (2 decimales)
#define MULTIPLICADORFLOAT  100  // Ejemplo: 9.81 × 100 = 981


/**
 * @brief Estructura que representa el estado interno y la configuración del sensor MPU6050.
 *
 * Contiene los punteros a funciones de acceso I2C, los datos crudos del acelerómetro y giroscopio,
 * información de calibración y offset, buffers para filtro de media móvil y variables convertidas
 * a unidades físicas.
 */
typedef struct {
    /**
     * @brief Función de escritura I2C por DMA.
     */
    int (*escribir_i2c_dma)(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void));

    /**
     * @brief Función de lectura I2C por DMA.
     */
    int (*leer_i2c_dma)(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void));

    // ------------------- Datos crudos -------------------

    int16_t ax;  /**< Aceleración cruda en eje X */
    int16_t ay;  /**< Aceleración cruda en eje Y */
    int16_t az;  /**< Aceleración cruda en eje Z */
    int16_t gx;  /**< Velocidad angular cruda en eje X */
    int16_t gy;  /**< Velocidad angular cruda en eje Y */
    int16_t gz;  /**< Velocidad angular cruda en eje Z */

    // ------------------- Calibración -------------------

    int32_t calib_ax; /**< Acumulador para calibración acelerómetro eje X */
    int32_t calib_ay;
    int32_t calib_az;
    int32_t calib_gx; /**< Acumulador para calibración giroscopio eje X */
    int32_t calib_gy;
    int32_t calib_gz;

    // ------------------- Offsets -------------------

    int16_t offset_ax; /**< Offset de acelerómetro eje X */
    int16_t offset_ay;
    int16_t offset_az;
    int16_t offset_gx; /**< Offset de giroscopio eje X */
    int16_t offset_gy;
    int16_t offset_gz;

    // ------------------- Datos convertidos -------------------

    int16_t ax_real; /**< Aceleración en eje X [m/s² × 100] */
    int16_t ay_real; /**< Aceleración en eje Y [m/s² × 100] */
    int16_t az_real; /**< Aceleración en eje Z [m/s² × 100] */
    int16_t gx_real; /**< Velocidad angular en eje X [°/s × 100] */
    int16_t gy_real;
    int16_t gz_real;

    // ------------------- Filtro de media móvil -------------------

    int16_t buf_ax[MPU_MEDIA_LEN]; /**< Buffer de acelerómetro eje X */
    int16_t buf_ay[MPU_MEDIA_LEN];
    int16_t buf_az[MPU_MEDIA_LEN];
    int16_t buf_gx[MPU_MEDIA_LEN]; /**< Buffer de giroscopio eje X */
    int16_t buf_gy[MPU_MEDIA_LEN];
    int16_t buf_gz[MPU_MEDIA_LEN];

    int32_t sum_ax; /**< Suma de muestras para filtro en eje X (acelerómetro) */
    int32_t sum_ay;
    int32_t sum_az;
    int32_t sum_gx; /**< Suma de muestras para filtro en eje X (giroscopio) */
    int32_t sum_gy;
    int32_t sum_gz;

    uint8_t buf_index; /**< Índice circular para los buffers */

    /**
     * @brief Unión para descomponer bytes a enteros (usado en lectura).
     */
    u_conv decom;

    /**
     * @brief Buffer crudo de lectura de 14 bytes desde el MPU6050.
     */
    uint8_t ReadBuff[14];
    /**
     * @brief Bandera para detectar el USO del DMA
     */
    uint8_t isIni;

} MPU6050_Driver_t;

// ------------------------------------------------------
// ➤ Prototipos de funciones públicas
// ------------------------------------------------------

/**
 * @brief Inicializa el sensor MPU6050.
 *
 * Sale del modo sleep y configura las escalas por defecto para acelerómetro y giroscopio.
 * Además guarda las funciones de escritura y lectura DMA para usarlas luego.
 *
 * @param mpu6050_i2c_write_dma_ta Función de escritura I2C DMA.
 * @param mpu6050_i2c_read_dma_ta Función de lectura I2C DMA.
 * @param mpu6050_hw Puntero a la estructura del sensor.
 */
void MPU6050_Init(int (*mpu6050_i2c_write_dma_ta)(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void)),
                  int (*mpu6050_i2c_read_dma_ta)(uint8_t dev, uint8_t reg, uint8_t *data, size_t len, void (*callback)(void)),
                  MPU6050_Driver_t *mpu6050_hw);

/**
 * @brief Decodifica los datos crudos leídos desde el sensor MPU6050.
 *
 * Toma un buffer de 14 bytes y separa los valores de aceleración y giroscopio en los ejes X, Y, Z.
 *
 * @param Buff Puntero al buffer que contiene los datos crudos.
 * @param size Tamaño del buffer (debe ser 14).
 * @param mpu6050_hw Puntero a la estructura del sensor.
 */
void MPU6050_Read(uint8_t *Buff, size_t size, MPU6050_Driver_t *mpu6050_hw);

/**
 * @brief Convierte los valores crudos del sensor a unidades físicas con filtro de media móvil.
 *
 * Aplica compensación de offset, filtra con media móvil y convierte a m/s² y °/s (escala fija).
 *
 * @param mpu6050_hw Puntero a la estructura del sensor.
 */
void MPU6050_Conver(MPU6050_Driver_t *mpu6050_hw);

/**
 * @brief Inicializa los acumuladores para calibración del MPU6050.
 *
 * Debe llamarse antes de acumular muestras en reposo.
 *
 * @param mpu6050_hw Puntero a la estructura del sensor.
 */
void MPU6050_CalibInit(MPU6050_Driver_t *mpu6050_hw);

/**
 * @brief Acumula una muestra de lectura para calibrar el sensor.
 *
 * Debe llamarse repetidamente mientras el sensor está quieto.
 *
 * @param mpu6050_hw Puntero a la estructura del sensor.
 */
void MPU6050_CalibSetp(MPU6050_Driver_t *mpu6050_hw);

/**
 * @brief Finaliza la calibración y calcula los valores de offset.
 *
 * Usa las muestras acumuladas para establecer los valores de offset de acelerómetro y giroscopio.
 *
 * @param mpu6050_hw Puntero a la estructura del sensor.
 */
void MPU6050_CalibFinish(MPU6050_Driver_t *mpu6050_hw);
#endif /* MPU6050_H_ */
