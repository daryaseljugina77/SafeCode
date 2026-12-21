cmake_minimum_required(VERSION 3.16)
project(SafeCode VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(OpenSSL REQUIRED)
add_executable(safecode
    gui/main.cpp AuthService.cpp SafeCodeService.cpp
    DataTransaction.cpp FileManager.cpp Progress.cpp Task.cpp Seed.cpp)
target_link_libraries(safecode PRIVATE Qt6::Widgets OpenSSL::Crypto)
target_compile_options(safecode PRIVATE -Wall -Wextra -pedantic)
