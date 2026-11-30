cmake_minimum_required(VERSION 4.3)
project(Copy_Tool LANGUAGES CXX)

# ---- Language standard -------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)   # fail at configure time instead of silently falling back
set(CMAKE_CXX_EXTENSIONS OFF)         # -std=c++20, not -std=gnu++20

# ---- Options -----------------------------------------------------------------
option(COPY_TOOL_WERROR "Treat warnings as errors" ON)
option(COPY_TOOL_TSAN   "Use ThreadSanitizer instead of ASan+UBSan in Debug (GCC/Clang only)" OFF)

# ASan (MSVC) conflicts with the /RTC1 runtime checks that CMake adds to Debug.
# Must be set before the targets are created.
if(MSVC)
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
endif()

# ---- Dependencies ------------------------------------------------------------
find_package(Boost REQUIRED COMPONENTS program_options)

# ---- Targets -----------------------------------------------------------------
add_executable(Copy_Tool main.cpp
        src/reader.cpp
        src/writer.cpp
        Copy_Tool.h
        src/parser.cpp
        src/validator.cpp
        src/copy_file.cpp
)
target_link_libraries(Copy_Tool PRIVATE Boost::program_options)

add_executable(Benchmark benchmark.cpp)

# ---- Warnings (Copy_Tool only) -----------------------------------------------
if(MSVC)
    target_compile_options(Copy_Tool PRIVATE /W4 /permissive-)
    if(COPY_TOOL_WERROR)
        target_compile_options(Copy_Tool PRIVATE /WX)
    endif()
else()
    target_compile_options(Copy_Tool PRIVATE -Wall -Wextra -Wpedantic)
    if(COPY_TOOL_WERROR)
        target_compile_options(Copy_Tool PRIVATE -Werror)
    endif()
endif()

# ---- Sanitizers (Debug only, Copy_Tool only) ---------------------------------
if(MSVC)
    # MSVC supports AddressSanitizer only
    target_compile_options(Copy_Tool PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
else()
    if(COPY_TOOL_TSAN)
        set(COPY_TOOL_SAN_FLAGS -fsanitize=thread)           # TSan can't be combined with ASan
    else()
        set(COPY_TOOL_SAN_FLAGS -fsanitize=address,undefined)
    endif()
    target_compile_options(Copy_Tool PRIVATE
            $<$<CONFIG:Debug>:${COPY_TOOL_SAN_FLAGS}>
            $<$<CONFIG:Debug>:-fno-omit-frame-pointer>)
    target_link_options(Copy_Tool PRIVATE $<$<CONFIG:Debug>:${COPY_TOOL_SAN_FLAGS}>)
endif()
