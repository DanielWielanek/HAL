# CTest must reject both a nonzero exit AND an early exit(0) without PASS.
execute_process(COMMAND "${EXE}" "${CASE}"
  RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
message("${out}")
if(NOT err STREQUAL "")
  message("${err}")
endif()
if(NOT "${status}" STREQUAL "0")
  message(FATAL_ERROR "${CASE}: process status ${status}")
endif()
if(NOT out MATCHES "PASS ${CASE}(\r?\n|$)")
  message(FATAL_ERROR "${CASE}: missing PASS marker (early exit?)")
endif()
