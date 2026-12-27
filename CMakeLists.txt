prepare_source(PDCursesMod Bill-Gray/PDCursesMod 6a51cb8eb44263412709b038b0b60dc91c7d87eb curses.h)
set(PDCURSES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
file(GLOB PDCURSES_CORE_SOURCES CONFIGURE_DEPENDS "${PDCURSES_DIR}/pdcurses/*.c")
add_library(pdcurses STATIC
        ${PDCURSES_CORE_SOURCES}
        "${PDCURSES_DIR}/common/pdcclip.c"
        src/pdc_efi64dos.c
)
add_library(EFI64DOS::pdcurses ALIAS pdcurses)
target_include_directories(pdcurses PUBLIC "$<BUILD_INTERFACE:${PDCURSES_DIR}>")
target_link_libraries(pdcurses PUBLIC EFI64DOS::runtime)

install(TARGETS pdcurses EXPORT efi64dosTargets ARCHIVE DESTINATION lib)
install(FILES "${PDCURSES_DIR}/curses.h" "${PDCURSES_DIR}/panel.h"
    "${PDCURSES_DIR}/term.h" DESTINATION include)
