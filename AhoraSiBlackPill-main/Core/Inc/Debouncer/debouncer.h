

#ifndef INC_DEBOUNCER_DEBOUNCER_H_
#define INC_DEBOUNCER_DEBOUNCER_H_



#include <stdint.h>

#define MAX_INPUTS_DEBOUNCED		1

#define FALLING_EDGE				0
#define RISING_EDGE					1

#define SETED						1
#define CLEARED						0
#define DEBOUNCE_THRESHOLD 			3 // Cambiá esto según qué tan estable querés (2–5 recomendado)

typedef enum{
	DOWN,
	UP,
	FALLING,
	RISING
}e_Estados;

typedef struct{
	uint8_t value;
	e_Estados state;
	uint8_t val;
	void (*stateChanged)(e_Estados estado);
	uint8_t (*getInputState)();
	uint8_t counter;
}s_Input;


/**
 * @brief Inicializa el sistema de debounce.
 *
 * Esta función configura las variables y ajustes necesarios
 * para que el mecanismo de debounce funcione correctamente.
 */
void Debounce_Init();

/**
 * @brief Ejecuta la tarea de debounce.
 *
 * Esta función debe ser llamada periódicamente para procesar
 * la lógica de debounce y actualizar el estado de las entradas.
 */
void Debouncer_Task();

/**
 * @brief Agrega una nueva entrada al sistema de debounce.
 *
 * @param PIN Puntero al registro de entrada (por ejemplo, PINx).
 * @param POS Posición del bit de la entrada en el registro.
 * @param STATECHANGED Función de callback que se llama cuando el estado de la entrada cambia.
 * @return uint8_t Devuelve un identificador para la entrada agregada o un código de error si falla.
 */
uint8_t Debounce_Add(uint8_t (*AbstHard)(), void (*STATECHANGED)(e_Estados estado));

/**
 * @brief Actualiza el estado de una entrada específica.
 *
 * @param stateInput Puntero a la estructura de estado de la entrada que se va a actualizar.
 */
void inputState(s_Input *stateInput);

/**
 * @brief Obtiene el estado actual de una entrada específica.
 *
 * @param input Identificador de la entrada a consultar.
 * @return uint8_t Devuelve el estado actual de la entrada (por ejemplo, HIGH o LOW).
 */
uint8_t getInputState(uint8_t input);



#endif /* INC_DEBOUNCER_DEBOUNCER_H_ */
