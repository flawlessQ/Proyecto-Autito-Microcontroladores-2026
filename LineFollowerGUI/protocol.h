#pragma once
#include <QByteArray>
#include <cstdint>

/*
 * Protocolo UNER — estructura del frame:
 *
 *  [0..3]  HEADER   : "UNER"
 *  [4]     NBYTES   : N_payload + 1 (checksum)
 *  [5]     TOKEN    : ':'
 *  [6..X]  PAYLOAD  : primer byte = CMD, resto = datos (little-endian)
 *  [X+1]   CHECKSUM : XOR de todos los bytes anteriores incluido el header
 */

namespace Uner {

// PC → STM32
constexpr uint8_t CMD_START_IR    = 0x01; // Sin datos: inicia stream IR cada 100 ms
constexpr uint8_t CMD_STOP_IR     = 0x02; // Sin datos: detiene stream IR
constexpr uint8_t CMD_MODE_FOLLOW = 0x20; // Sin datos: pasa a modo seguidor de línea
constexpr uint8_t CMD_MODE_IDLE   = 0x21; // Sin datos: pasa a modo espera
constexpr uint8_t CMD_MODE_TOGGLE = 0x22; // Sin datos: alterna espera/seguidor

// STM32 → PC
constexpr uint8_t CMD_IR_DATA    = 0x10; // Payload: uint16 ir[0], ir[1], ir[2] (6 bytes, little-endian)
constexpr uint8_t CMD_ACK_START  = 0x81; // ACK stream iniciado  — payload[1] = 0x01
constexpr uint8_t CMD_ACK_STOP   = 0x82; // ACK stream detenido  — payload[1] = 0x00
constexpr uint8_t CMD_UNKNOWN    = 0xFF; // CMD no reconocido    — payload[1] = cmd original

// PC → STM32
constexpr uint8_t CMD_SET_SPEED  = 0x30; // Payload: uint8 left (0–100 %), uint8 right (0–100 %)

// STM32 → PC
constexpr uint8_t CMD_MOTOR_DATA = 0x11; // Payload: uint8 left (0–100 %), uint8 right (0–100 %)
constexpr uint8_t CMD_HCSR04     = 0x12; // Payload: uint16 distance_cm (little-endian)

struct IrData {
    uint16_t ir[3]{};
};

struct MotorData {
    uint8_t left{};
    uint8_t right{};
};

struct HcsrData {
    uint16_t cm{};
};

QByteArray buildFrame(uint8_t cmd, const QByteArray &payload = {});
bool decodeIrData(const QByteArray &payload, IrData &out);

QByteArray buildSpeedFrame(uint8_t left, uint8_t right);
bool decodeMotorData(const QByteArray &payload, MotorData &out);
bool decodeHcsrData(const QByteArray &payload, HcsrData &out);

} // namespace Uner
