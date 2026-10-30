# SPDX-License-Identifier: GPL-3.0-or-later
# ctest: the readers on made-up bytes (Windows executables: wine needs CMAKE_CROSSCOMPILING_EMULATOR).

wxl_add_unit_test(wxl-formats-check SOURCES FormatsCheck.cpp LINK wxl-formats-corpus)
