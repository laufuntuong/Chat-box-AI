cmake_minimum_required(VERSION 3.15)
project(OfflineChatbot CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(LLAMA_CURL OFF CACHE BOOL "" FORCE)
set(LLAMA_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(LLAMA_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LLAMA_BUILD_SERVER OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/llama.cpp)

# 1. Chương trình console lõi chuẩn từ main
add_executable(chatbot
    src/main.cpp
    src/engine.cpp
)
target_link_libraries(chatbot PRIVATE llama)

# 2. App GUI Kiểu 2 (Win32 C++): tự động ghép các module của 3 thành viên nếu có mặt
set(WIN32_SOURCES
    src/app_win32.cpp
    src/engine.cpp
    src/sys_metrics.cpp
    src/model_benchmark.cpp
)
if (EXISTS "${CMAKE_SOURCE_DIR}/src/model_manager.cpp")
    list(APPEND WIN32_SOURCES src/model_manager.cpp)
endif()
if (EXISTS "${CMAKE_SOURCE_DIR}/src/history_store.cpp")
    list(APPEND WIN32_SOURCES src/history_store.cpp)
endif()
if (EXISTS "${CMAKE_SOURCE_DIR}/src/context_manager.cpp")
    list(APPEND WIN32_SOURCES src/context_manager.cpp)
endif()
if (EXISTS "${CMAKE_SOURCE_DIR}/src/perf_monitor.cpp")
    list(APPEND WIN32_SOURCES src/perf_monitor.cpp)
endif()

add_executable(chatbot_win32 WIN32 ${WIN32_SOURCES})
target_link_libraries(chatbot_win32 PRIVATE llama comctl32 psapi)

if (MSVC)
    target_compile_options(chatbot PRIVATE /utf-8)
    target_compile_options(chatbot_win32 PRIVATE /utf-8)
endif()

set_target_properties(chatbot chatbot_win32
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
