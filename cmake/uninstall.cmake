# SPDX-License-Identifier: GPL-3.0-or-later
# Removes the files that "cmake --install" wrote, one by one, and nothing else.
if(NOT EXISTS ${MANIFEST})
    message(FATAL_ERROR "Nothing was installed from this build directory")
endif()
file(STRINGS ${MANIFEST} files)
foreach(file ${files})
    file(REMOVE "$ENV{DESTDIR}${file}")
endforeach()
