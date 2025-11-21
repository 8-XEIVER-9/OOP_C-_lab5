cmake_minimum_required(VERSION 3.14)
project(Lab05_Queue CXX)

# Устанавливаем стандарт C++20 (как ты просил, хотя для std::pmr достаточно 17)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Добавляем полезные предупреждения компилятора (помогает ловить ошибки)
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# --- Подключаем Google Test ---
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
# Для Windows (статическая линковка рантайма)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# --- Наше основное приложение ---
# ВАЖНО: main.cpp лежит в папке src, поэтому пишем src/main.cpp
add_executable(main src/main.cpp)

# Говорим, где искать хэдеры (папка include)
target_include_directories(main PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# --- Тесты ---
enable_testing()

# Создаем исполнимый файл тестов
add_executable(run_tests tests/test_runner.cpp)

# Тестам тоже нужно видеть наши хэдеры (my_queue.hpp)
target_include_directories(run_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Линкуем gtest_main (он содержит свой main, нам писать его не нужно)
target_link_libraries(run_tests PRIVATE gtest_main)

# Регистрация тестов в CTest
include(GoogleTest)
gtest_discover_tests(run_tests)