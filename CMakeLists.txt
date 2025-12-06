cmake_minimum_required(VERSION 4.0)
project(elf2arcc)

set(CMAKE_CXX_STANDARD 11)

add_executable(elf2arcc
        src/main.cpp
        src/ElfLoader.cpp
        src/ElfLocal.h
        include/ElfLoader.h
        include/types.h
)

target_include_directories(elf2arcc PRIVATE include)
