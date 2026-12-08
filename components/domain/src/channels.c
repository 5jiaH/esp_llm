#include "rc_domain/channels.h"

#include <string.h>

void rc_channels_init(rc_channels_t *channels, uint16_t value)
{
    if (channels == NULL) {
        return;
    }
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        channels->value[i] = value;
    }
}

bool rc_channels_value_valid(uint16_t value)
{
    return value <= RC_CHANNEL_VALUE_MAX;
}

static void put_bits(uint8_t *buf, size_t bit_off, uint32_t val, unsigned nbits)
{
    for (unsigned i = 0; i < nbits; ++i) {
        const size_t pos = bit_off + i;
        uint8_t *byte = &buf[pos >> 3];
        const uint8_t mask = (uint8_t)(1u << (pos & 7u));
        if ((val >> i) & 1u) {
            *byte |= mask;
        } else {
            *byte &= (uint8_t)~mask;
        }
    }
}

static uint32_t get_bits(const uint8_t *buf, size_t bit_off, unsigned nbits)
{
    uint32_t v = 0;
    for (unsigned i = 0; i < nbits; ++i) {
        const size_t pos = bit_off + i;
        const uint32_t bit = (buf[pos >> 3] >> (pos & 7u)) & 1u;
        v |= bit << i;
    }
    return v;
}

size_t rc_channels_pack(const rc_channels_t *channels, uint8_t *out, size_t out_len)
{
    if (channels == NULL || out == NULL || out_len < RC_CHANNELS_WIRE_BYTES) {
        return 0;
    }
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        if (!rc_channels_value_valid(channels->value[i])) {
            return 0;
        }
    }

    memset(out, 0, RC_CHANNELS_WIRE_BYTES);
    size_t bit = 0;
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        put_bits(out, bit, channels->value[i], RC_CHANNEL_BITS);
        bit += RC_CHANNEL_BITS;
    }
    return RC_CHANNELS_WIRE_BYTES;
}

bool rc_channels_unpack(const uint8_t *in, size_t in_len, rc_channels_t *channels)
{
    if (in == NULL || channels == NULL || in_len < RC_CHANNELS_WIRE_BYTES) {
        return false;
    }

    size_t bit = 0;
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        channels->value[i] = (uint16_t)get_bits(in, bit, RC_CHANNEL_BITS);
        bit += RC_CHANNEL_BITS;
    }
    return true;
}
