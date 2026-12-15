cmake_minimum_required(VERSION 3.20)
project(openmouse LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(openmouse WIN32
    src/main.cpp
    src/devices.cpp
    src/overlay.cpp
    src/config.cpp
)

target_compile_definitions(openmouse PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

target_link_libraries(openmouse PRIVATE user32 gdi32 shell32 ole32 uuid advapi32)

if(MSVC)
    # /utf-8: the sources are UTF-8 without a BOM. Without it MSVC assumes the
    # system ANSI codepage and mangles every non-ASCII character, wide string
    # literals included.
    target_compile_options(openmouse PRIVATE /W4 /permissive- /utf-8)
    set_target_properties(openmouse PROPERTIES LINK_FLAGS "/ENTRY:wWinMainCRTStartup")
else()
    target_compile_options(openmouse PRIVATE -Wall -Wextra -municode)
    target_link_options(openmouse PRIVATE -municode -static-libgcc -static-libstdc++)
endif()

add_executable(usb_autostart WIN32 src/usb_autostart.cpp)
set_target_properties(usb_autostart PROPERTIES OUTPUT_NAME "USB Auto-Start Setup")
target_compile_definitions(usb_autostart PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(usb_autostart PRIVATE user32 shell32 ole32 uuid)

if(MSVC)
    target_compile_options(usb_autostart PRIVATE /W4 /permissive- /utf-8)
    target_link_options(usb_autostart PRIVATE /ENTRY:wWinMainCRTStartup)
    set_property(TARGET usb_autostart PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
    target_compile_options(usb_autostart PRIVATE -Wall -Wextra -municode)
    target_link_options(usb_autostart PRIVATE -municode -static)
endif()
