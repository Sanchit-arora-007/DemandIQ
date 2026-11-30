
cmake_minimum_required(VERSION 3.20)

project(DemandIQ VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(DEMANDIQ_BUILD_GUI
    "Build the GTK 3 desktop application when GTK is available" ON)

option(DEMANDIQ_BUILD_TESTS
    "Build automated tests" ON)

add_library(demandiq_core STATIC
    src/product.c
)

target_include_directories(demandiq_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(NOT MSVC)
    target_link_libraries(demandiq_core PUBLIC m)
    target_compile_options(demandiq_core PRIVATE
        -Wall -Wextra -Wpedantic
    )
endif()

add_executable(demandiq
    src/main.c
)

target_link_libraries(demandiq PRIVATE demandiq_core)

if(DEMANDIQ_BUILD_TESTS)
    enable_testing()

    add_executable(demandiq_tests
        tests/test_demandiq.c
    )

    target_link_libraries(demandiq_tests PRIVATE demandiq_core)

    add_test(NAME DemandIQTests COMMAND demandiq_tests)

    set_tests_properties(DemandIQTests PROPERTIES
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
endif()

if(DEMANDIQ_BUILD_GUI)
    find_package(PkgConfig QUIET)

    if(PkgConfig_FOUND)
        pkg_check_modules(GTK3 QUIET IMPORTED_TARGET gtk+-3.0)
    endif()

    if(GTK3_FOUND)
        add_executable(demandiq_desktop
            src/gui_main.c
        )

        target_link_libraries(demandiq_desktop PRIVATE
            demandiq_core
            PkgConfig::GTK3
        )

        target_compile_options(demandiq_desktop PRIVATE
            -Wall -Wextra -Wpedantic
        )

        message(STATUS
            "DemandIQ desktop GUI enabled (GTK 3 found)"
        )
    else()
        message(WARNING
            "GTK 3 development files not found: desktop target skipped; CLI and tests remain available"
        )
    endif()
endif()
