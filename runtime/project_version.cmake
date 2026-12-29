# Reads the VERSION file into CW_PROJECT_VERSION, or stops. Its own file so that
# tools/project_version_test.sh can run it without configuring the runtime:
#   cmake -DCW_VERSION_FILE=<file> -P runtime/project_version.cmake
# CW_PROJECT_VERSION_NUMBERS is the same without the -alpha.N, for what takes only numbers.
# tools/project_version.sh has the same rules for the packaging scripts.
if(NOT CW_VERSION_FILE)
    set(CW_VERSION_FILE "${CMAKE_CURRENT_LIST_DIR}/../VERSION")
endif()
file(STRINGS "${CW_VERSION_FILE}" _cw_version_lines)
list(LENGTH _cw_version_lines _cw_version_count)
set(CW_PROJECT_VERSION "${_cw_version_lines}")
if(NOT _cw_version_count EQUAL 1 OR
   NOT CW_PROJECT_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+(-(alpha|beta|rc)\\.[0-9]+)?$")
    message(FATAL_ERROR "VERSION must hold one line, MAJOR.MINOR.PATCH, with -alpha.N, -beta.N "
        "or -rc.N before a full release; it says '${CW_PROJECT_VERSION}'")
endif()
string(REGEX REPLACE "-.*$" "" CW_PROJECT_VERSION_NUMBERS "${CW_PROJECT_VERSION}")
