# Deprecated EFI64-DOS PDCursesMod backend

This repository is archived for older EFI64-DOS builds. Use [EFI64-DOS/ncurses](https://github.com/EFI64-DOS/ncurses) and link `EFI64DOS::ncurses` or `-lncurses` for new builds. Recompile applications against the matching header and archive.

## Historical build instructions

Provides the [ANSI terminal adapter](src/pdc_efi64dos.c) and the `EFI64DOS::pdcurses` SDK target. Build `CURSES.EXE` in the combined workspace for a native example.

## Workspace build

This repository is part of the [EFI64-DOS organization](https://github.com/EFI64-DOS). Follow the [workspace clone instructions](https://github.com/EFI64-DOS/system#clone-the-workspace) and [build prerequisites](https://github.com/EFI64-DOS/system#build). Keep `curses/` alongside `system/` and run the following commands from their parent directory.

```sh
cmake -S system -B cmake-build-debug -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/system/x86_64-efi-toolchain.cmake"
cmake --build cmake-build-debug --target pdcurses -j4
```

CMake fetches the revision pinned in [CMakeLists.txt](CMakeLists.txt) into the ignored `upstream/` directory. Existing checkouts are preserved.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSE).

[Bill-Gray/PDCursesMod at 6a51cb8](https://github.com/Bill-Gray/PDCursesMod/tree/6a51cb8eb44263412709b038b0b60dc91c7d87eb) · public domain core

`CURSES.EXE` uses the core and common clipboard implementation. See upstream directory notices for individual files.
