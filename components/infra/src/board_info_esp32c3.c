#include "rc_infra/board_info_esp32c3.h"

static const char *board_name(const rc_board_info_t *self)
{
    (void)self;
    return "ESP32-C3";
}

static const rc_board_info_t s_board_info = {
    .name = board_name,
};

const rc_board_info_t *rc_board_info_esp32c3(void)
{
    return &s_board_info;
}
