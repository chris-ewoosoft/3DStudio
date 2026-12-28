# CheckNoOpenInventor.cmake - T033 acceptance check.
#
# Scans an install/package directory for files or symbols that would indicate
# a runtime dependency on Open Inventor. Exits non-zero (and prints the
# offending files) when any forbidden pattern is found.
#
# Required variables:
#   INSTALL_DIR        - directory to scan (package install root)
#   FORBIDDEN_PATTERNS - semicolon-separated list of case-insensitive patterns
#
# Usage:
#   cmake -D INSTALL_DIR=... -D FORBIDDEN_PATTERNS="OpenInventor;SoWin" -P CheckNoOpenInventor.cmake

if(NOT DEFINED INSTALL_DIR)
  message(FATAL_ERROR "INSTALL_DIR is required")
endif()
if(NOT DEFINED FORBIDDEN_PATTERNS)
  message(FATAL_ERROR "FORBIDDEN_PATTERNS is required")
endif()
if(NOT EXISTS "${INSTALL_DIR}")
  message(FATAL_ERROR "INSTALL_DIR does not exist: ${INSTALL_DIR}")
endif()

# 1. File-name scan: any file whose name contains a forbidden pattern.
set(findings "")
file(GLOB_RECURSE all_files "${INSTALL_DIR}/*")
foreach(pattern IN LISTS FORBIDDEN_PATTERNS)
  string(TOLOWER "${pattern}" lower_pattern)
  foreach(f IN LISTS all_files)
    get_filename_component(name "${f}" NAME)
    string(TOLOWER "${name}" lower_name)
    if(name MATCHES "${lower_pattern}")
      list(APPEND findings "${f}")
    endif()
  endforeach()
endforeach()

# 2. Binary-content scan: search DLL/EXE files for forbidden symbol strings
#    (import tables store DLL names as plain ASCII/UTF-16).
foreach(f IN LISTS all_files)
  get_filename_component(ext "${f}" EXT)
  if(ext MATCHES "^(dll|exe)$")
    file(READ "${f}" _content OFFSET 0 LIMIT 20000000)
    foreach(pattern IN LISTS FORBIDDEN_PATTERNS)
      if(_content MATCHES "${pattern}")
        list(APPEND findings "${f} (content match: ${pattern})")
      endif()
    endforeach()
  endif()
endforeach()

list(REMOVE_DUPLICATES findings)

if(findings)
  message(FATAL_ERROR "Open Inventor runtime dependency detected in packaged tree:\n  " ${findings})
else()
  message(STATUS "Open Inventor check PASSED: no forbidden runtime references in ${INSTALL_DIR}")
endif()