# =============================================================================
# X-COM: UFO Defense - static recompilation hosts (64-bit, clang-cl)
#
#   py -3 run_lift.py geoscape   # -> src/recomp/gen/geoscape/ (also tactical, intro)
#   build.cmd                    # -> build/geoscape.exe, tactical.exe, intro.exe
# One host per lifted program; each gen/ folder present gets built.
# =============================================================================
cmake_minimum_required(VERSION 3.20)
project(xcom C)

set(PCRECOMP ${CMAKE_SOURCE_DIR}/../pcrecomp CACHE PATH "pcrecomp checkout")
if(NOT EXISTS ${PCRECOMP}/runtime/dos32/dos32.c)
  message(FATAL_ERROR "pcrecomp at ${PCRECOMP} has no runtime/dos32; set -DPCRECOMP=")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

set(ANY OFF)
foreach(P geoscape tactical intro)
  set(G ${CMAKE_SOURCE_DIR}/src/recomp/gen/${P})
  file(GLOB GEN ${G}/recomp_*.c)
  if(NOT GEN)
    continue()
  endif()
  set(ANY ON)
  add_executable(${P} ${GEN} ${G}/image_data.c ${PCRECOMP}/runtime/dos32/dos32.c src/runtime/main.c)
  target_include_directories(${P} PRIVATE ${G} ${PCRECOMP}/runtime/dos32 ${PCRECOMP}/runtime/recomp32)
  target_compile_definitions(${P} PRIVATE _CRT_SECURE_NO_WARNINGS RECOMP_YIELD_EVERY=256u RECOMP_DOS32_VGA
    XCOM_PROG="${P}")
  set_source_files_properties(${GEN} ${G}/image_data.c PROPERTIES
    COMPILE_OPTIONS "/w;-fno-strict-aliasing;-fwrapv;/O1")
  target_link_libraries(${P} PRIVATE winmm user32 gdi32)
endforeach()
if(NOT ANY)
  message(FATAL_ERROR "src/recomp/gen is empty: run `py -3 run_lift.py geoscape` first")
endif()
