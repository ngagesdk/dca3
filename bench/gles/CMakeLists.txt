# gta3glbench - OpenGL ES (Hybrid Rasteroid) rendering benchmark for the GTA III port.
#   cmake -G Ninja -S projects/gta3/bench/gles -B build-glbench \
#         -DCMAKE_TOOLCHAIN_FILE=$NGAGESDK/cmake/ngage-toolchain.cmake
# Writes E:\gta3gl.txt. Needs libEGL.dll and libGLES_CM_NoE.dll in \System\Libs
# (installed by gta3glbench.sis, or copied by hand from projects/gles/rasteroid).
cmake_minimum_required(VERSION 3.10)
project(gta3glbench C CXX)

if(NOT NGAGESDK)
  message(FATAL_ERROR "Configure with the N-Gage toolchain file.")
endif()

# Reuse the window/EGL glue from the toolchain's gles sample.
set(GLES_SAMPLE "${CMAKE_CURRENT_SOURCE_DIR}/../../../gles")

add_executable(gta3glbench main.c ../common/city.c ${GLES_SAMPLE}/src/ngage_window.cpp)
target_include_directories(gta3glbench PRIVATE ${GLES_SAMPLE}/src ../common)
set_property(TARGET gta3glbench PROPERTY C_STANDARD 99)
if(COMMAND ngage_gcc2_sources)
  ngage_gcc2_sources(${GLES_SAMPLE}/src/ngage_window.cpp)   # derives from CBase
endif()
target_compile_options(gta3glbench PRIVATE $<$<COMPILE_LANGUAGE:C>:-O2 -marm>)

target_link_libraries(gta3glbench PRIVATE libgles_cm_noe libegl cone ws32 euser ${EPOC_LIB}/estlib.lib)
target_link_options(gta3glbench PRIVATE "SHELL:-s UID1=0x1000007a" "SHELL:-s UID2=0x100039ce" "SHELL:-s UID3=0x10005682")
ngage_exe(gta3glbench UID3 0x10005682 STACK 0x8000 HEAP 0x1000 0x400000)

set(RASTEROID "${GLES_SAMPLE}/rasteroid")
foreach(_dll libEGL.dll libGLES_CM_NoE.dll)
  add_custom_command(TARGET gta3glbench POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${RASTEROID}/${_dll}" "$<TARGET_FILE_DIR:gta3glbench>/${_dll}")
endforeach()

file(TO_NATIVE_PATH "${CMAKE_CURRENT_BINARY_DIR}/gta3glbench.exe" BENCH_EXE)
file(TO_NATIVE_PATH "${RASTEROID}" RASTEROID_NATIVE)
configure_file(res/gta3glbench.pkg.in "${CMAKE_CURRENT_BINARY_DIR}/gta3glbench.pkg" @ONLY NEWLINE_STYLE CRLF)
if(CMAKE_HOST_WIN32 AND EXISTS "${_NGAGE_TOOLS_DIR}/makesis.exe")
  add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/gta3glbench.sis"
    COMMAND "${_NGAGE_TOOLS_DIR}/makesis.exe" gta3glbench.pkg gta3glbench.sis
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    DEPENDS gta3glbench "${CMAKE_CURRENT_BINARY_DIR}/gta3glbench.pkg"
    VERBATIM)
  add_custom_target(gta3glbench_sis ALL DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/gta3glbench.sis")
endif()
