# Re-evaluate both HEADs even when Ninja has no reason to rerun configure.
function(revision dir ref fallback name)
  if(EXISTS "${dir}/.git")
    execute_process(COMMAND git -C "${dir}" rev-parse --verify "${ref}"
      RESULT_VARIABLE result OUTPUT_VARIABLE hash OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(result STREQUAL "0" AND hash MATCHES "^[0-9a-f]+$")
      set(fallback "${hash}")
    endif()
  endif()
  set(${name} "${fallback}" PARENT_SCOPE)
endfunction()
revision("${GAME}" HEAD unknown game_id)
revision("${GAME}" HEAD:data unknown data_id)
revision("${ENGINE}" HEAD "${DEFAULT_ENGINE}" engine_id)
file(CONFIGURE OUTPUT "${OUTPUT}" CONTENT
  "#pragma once\n#define WW2_REVISION \"game=@game_id@ strategikon=@engine_id@ data=@data_id@\"\n" @ONLY)
