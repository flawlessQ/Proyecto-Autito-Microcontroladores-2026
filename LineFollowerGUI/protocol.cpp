#include "protocol.h"

namespace Uner {

static uint8_t xorBytes(const QByteArray &data, int count)
{
    uint8_t cs = 0;
    for (int i = 0; i < count; i++)
        cs ^= static_cast<uint8_t>(data[i]);
    return cs;
}

QByteArray buildFrame(uint8_t cmd, const QByteArray &payload)
{
    QByteArray frame;
    frame += "UNER";
    frame += char(1 + payload.size() + 1); // NBYTES = cmd + payload + checksum
    frame += ':';
    frame += char(cmd);
    frame += payload;
    frame += char(xorBytes(frame, frame.size()));
    return frame;
}

bool decodeIrData(const QByteArray &payload, IrData &out)
{
    if (payload.size() < 6)
        return false;

    const auto *p = reinterpret_cast<const uint8_t *>(payload.constData());
    for (int i = 0; i < 3; i++)
        out.ir[i] = static_cast<uint16_t>(p[i * 2]) | (static_cast<uint16_t>(p[i * 2 + 1]) << 8);

    return true;
}

QByteArray buildSpeedFrame(uint8_t left, uint8_t right)
{
    QByteArray payload;
    payload += char(left);
    payload += char(right);
    return buildFrame(CMD_SET_SPEED, payload);
}

bool decodeMotorData(const QByteArray &payload, MotorData &out)
{
    if (payload.size() < 2)
        return false;
    out.left  = static_cast<uint8_t>(payload[0]);
    out.right = static_cast<uint8_t>(payload[1]);
    return true;
}

bool decodeHcsrData(const QByteArray &payload, HcsrData &out)
{
    if (payload.size() < 2)
        return false;
    out.cm = static_cast<uint16_t>(static_cast<uint8_t>(payload[0]))
           | static_cast<uint16_t>(static_cast<uint8_t>(payload[1]) << 8);
    return true;
}

} // namespace Uner
