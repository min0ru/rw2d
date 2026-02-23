# cmake/test_smoke_compile.cmake
#
# Smoke-compile a robot source: verify rw1_comp exits 0 (no compile errors).
# Does NOT compare output to a reference — use test_compile_robot.cmake for that.
# Invoked by CTest via cmake -P with the following variables:
#   COMPILER  - path to rw1_comp executable
#   SOURCE    - path to input .rw1 source file
#   WORKDIR   - writable directory for temporary files

get_filename_component(stem "${SOURCE}" NAME_WE)
get_filename_component(src_dir "${SOURCE}" DIRECTORY)
set(tmp_src "${WORKDIR}/${stem}_smoke.rw1")
set(tmp_out "${WORKDIR}/${stem}_smoke.rw0")

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E copy "${SOURCE}" "${tmp_src}"
    RESULT_VARIABLE rc
)
if(rc)
    message(FATAL_ERROR "Failed to copy ${SOURCE} to ${tmp_src}")
endif()

# Copy .rwi include files with uppercase names — rw1_comp uppercases all paths
# before fopen(), so on case-sensitive Linux the file must exist in UPPER.RWI form.
file(GLOB _rwi_files "${src_dir}/*.rwi" "${src_dir}/*.RWI")
foreach(_rwi ${_rwi_files})
    get_filename_component(_rwi_name "${_rwi}" NAME)
    string(TOUPPER "${_rwi_name}" _rwi_upper)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E copy "${_rwi}" "${WORKDIR}/${_rwi_upper}"
    )
endforeach()

execute_process(
    COMMAND "${COMPILER}" "${tmp_src}"
    RESULT_VARIABLE rc
)
execute_process(COMMAND "${CMAKE_COMMAND}" -E remove -f "${tmp_src}" "${tmp_out}")
if(rc)
    message(FATAL_ERROR "rw1_comp failed on ${SOURCE} (exit ${rc})")
endif()

message(STATUS "smoke_compile OK: ${stem}")
