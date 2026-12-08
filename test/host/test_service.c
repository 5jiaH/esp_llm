#include "unity.h"

#include "rc_service/service.h"

static const char *mock_name(const rc_board_info_t *self)
{
    (void)self;
    return "mock-board";
}

static const rc_board_info_t s_mock_board = { .name = mock_name };

void setUp(void)
{
}

void tearDown(void)
{
}

static void test_fallback_when_null(void)
{
    rc_service_init(NULL);
    TEST_ASSERT_EQUAL_STRING("unknown", rc_service_board_name());
}

static void test_injected_board_name(void)
{
    rc_service_init(&s_mock_board);
    TEST_ASSERT_EQUAL_STRING("mock-board", rc_service_board_name());
}

static void test_board_without_name_fn_falls_back(void)
{
    static const rc_board_info_t empty = { .name = NULL };
    rc_service_init(&empty);
    TEST_ASSERT_EQUAL_STRING("unknown", rc_service_board_name());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_fallback_when_null);
    RUN_TEST(test_injected_board_name);
    RUN_TEST(test_board_without_name_fn_falls_back);
    return UNITY_END();
}
