#include "rc_service/service.h"

#include <stddef.h>

static const rc_board_info_t *s_board;

void rc_service_init(const rc_board_info_t *board)
{
    s_board = board;
}

const char *rc_service_board_name(void)
{
    if (s_board == NULL || s_board->name == NULL) {
        return "unknown";
    }
    return s_board->name(s_board);
}
