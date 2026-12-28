prepare_source(PDCursesMod Bill-Gray/PDCursesMod 6a51cb8eb44263412709b038b0b60dc91c7d87eb curses.h)
set(PDCURSES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
file(GLOB PDCURSES_CORE_SOURCES CONFIGURE_DEPENDS "${PDCURSES_DIR}/pdcurses/*.c")
set(curses_sources
        ${PDCURSES_CORE_SOURCES}
        "${PDCURSES_DIR}/common/pdcclip.c"
        src/pdc_efi64dos.c
)
add_library(pdcurses STATIC ${curses_sources})
add_library(kernel_curses STATIC ${curses_sources})
target_include_directories(kernel_curses PRIVATE "${PDCURSES_DIR}")
target_link_libraries(kernel_curses PRIVATE kernel_platform)
add_library(EFI64DOS::pdcurses ALIAS pdcurses)
target_include_directories(pdcurses PUBLIC "$<BUILD_INTERFACE:${PDCURSES_DIR}>")
target_link_libraries(pdcurses PUBLIC EFI64DOS::runtime)

install(TARGETS pdcurses EXPORT efi64dosTargets ARCHIVE DESTINATION lib)
install(FILES "${PDCURSES_DIR}/curses.h" "${PDCURSES_DIR}/panel.h"
    "${PDCURSES_DIR}/term.h" DESTINATION include)
target_compile_definitions(kernel_curses PRIVATE ${NEWLIB_CLOCK_FEATURES})
target_compile_definitions(pdcurses PRIVATE HAVE_CLOCK_GETTIME)
