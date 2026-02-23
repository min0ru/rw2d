# cmake/test_compile_robot.cmake
#
# Compile a robot source file and compare the output to a reference binary.
# Invoked by CTest via cmake -P with the following variables:
#   COMPILER   - path to rw1_comp executable
#   SOURCE     - path to input .rw1 source file
#   REFERENCE  - path to reference .rw0 binary
#   WORKDIR    - writable directory for temporary files
#
# The test fails if compilation fails or the output differs from REFERENCE.

get_filename_component(stem "${SOURCE}" NAME_WE)
get_filename_component(src_dir "${SOURCE}" DIRECTORY)
set(tmp_src "${WORKDIR}/${stem}_test.rw1")
set(tmp_out "${WORKDIR}/${stem}_test.rw0")

# Copy source into workdir so rw1_comp writes its output there.
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E copy "${SOURCE}" "${tmp_src}"
    RESULT_VARIABLE rc
)
if(rc)
    message(FATAL_ERROR "Failed to copy ${SOURCE} to ${tmp_src}")
endif()

# Copy any .rwi include files from the source directory into workdir so the
# compiler can resolve +include directives (e.g. +rw1_std.rwi).
# The compiler uppercases all filenames, so copy with both original and
# uppercase names to satisfy case-sensitive Linux filesystems.
file(GLOB _rwi_files "${src_dir}/*.rwi" "${src_dir}/*.RWI")
foreach(_rwi ${_rwi_files})
    get_filename_component(_rwi_name "${_rwi}" NAME)
    string(TOUPPER "${_rwi_name}" _rwi_upper)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E copy "${_rwi}" "${WORKDIR}/${_rwi_upper}"
    )
endforeach()

# Compile.
execute_process(
    COMMAND "${COMPILER}" "${tmp_src}"
    RESULT_VARIABLE rc
)
execute_process(COMMAND "${CMAKE_COMMAND}" -E remove "${tmp_src}")
if(rc)
    message(FATAL_ERROR "rw1_comp failed on ${SOURCE} (exit ${rc})")
endif()

# Compare output to reference.
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E compare_files "${tmp_out}" "${REFERENCE}"
    RESULT_VARIABLE rc
)
execute_process(COMMAND "${CMAKE_COMMAND}" -E remove "${tmp_out}")
if(rc)
    message(FATAL_ERROR
        "Compiled output of ${SOURCE} does not match reference ${REFERENCE}")
endif()

message(STATUS "compile_robot OK: ${stem}")
