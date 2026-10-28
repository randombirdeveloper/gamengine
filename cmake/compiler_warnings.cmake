if(NOT CMAKE_GENERATOR STREQUAL "Ninja")
    message(FATAL_ERROR "Constitutional build rule violation: Ninja generator (-G Ninja) is mandatory.")
endif()

add_library(engine_strict_c17_flags INTERFACE)

if(MINGW)
    target_compile_definitions(engine_strict_c17_flags INTERFACE __USE_MINGW_ANSI_STDIO=1)
endif()

if(MSVC)
    target_compile_options(engine_strict_c17_flags INTERFACE
        /W4
        /WX
        /permissive-
        /std:c17
        /we4244
        /we4267
        /we4456
        /we4701
    )
    if(ENGINE_ENABLE_SANITIZERS)
        target_compile_options(engine_strict_c17_flags INTERFACE /fsanitize=address)
    endif()
else()
    target_compile_options(engine_strict_c17_flags INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -Wconversion
        -Wsign-conversion
        -Wshadow
        -Wstrict-prototypes
        -Wmissing-prototypes
        -Wundef
        -Wvla
        -Wdouble-promotion
        -Wformat=2
        -fno-common
    )
    if(ENGINE_ENABLE_SANITIZERS)
        if(MINGW)
            target_compile_options(engine_strict_c17_flags INTERFACE
                -fsanitize=undefined
                -fsanitize-undefined-trap-on-error
            )
        else()
            target_compile_options(engine_strict_c17_flags INTERFACE -fsanitize=address,undefined)
            target_link_options(engine_strict_c17_flags INTERFACE -fsanitize=address,undefined)
        endif()
    endif()
endif()
