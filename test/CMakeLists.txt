cmake_minimum_required(VERSION 3.20)

project(rc_host_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

enable_testing()

# 宿主单测框架：Unity（随仓库自带，与 ESP-IDF 同一套断言 API）
add_library(unity STATIC third_party/unity/unity.c)
target_include_directories(unity PUBLIC third_party/unity)

set(RC_COMPONENTS "${CMAKE_CURRENT_SOURCE_DIR}/../components")

# 被测纯逻辑（domain 为纯头文件接口；service 为纯 C 实现，均不依赖 ESP-IDF）
add_library(rc_logic STATIC
    "${RC_COMPONENTS}/domain/src/channels.c"
    "${RC_COMPONENTS}/domain/src/mixing.c"
    "${RC_COMPONENTS}/service/src/service.c"
)
target_include_directories(rc_logic PUBLIC
    "${RC_COMPONENTS}/domain/include"
    "${RC_COMPONENTS}/service/include"
)

# 每个测试文件生成一个可执行，由 CTest 统一驱动
add_executable(test_service host/test_service.c)
target_link_libraries(test_service PRIVATE rc_logic unity)
add_test(NAME service COMMAND test_service)

add_executable(test_channels host/test_channels.c)
target_link_libraries(test_channels PRIVATE rc_logic unity)
add_test(NAME channels COMMAND test_channels)

add_executable(test_mixing host/test_mixing.c)
target_link_libraries(test_mixing PRIVATE rc_logic unity)
add_test(NAME mixing COMMAND test_mixing)
