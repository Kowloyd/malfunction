include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.7.1
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(Catch2)

add_executable(mf_dsp_tests
    unit/test_rng.cpp
    unit/test_oscillator.cpp
    unit/test_adsr.cpp
    unit/test_voice_allocator.cpp
    unit/test_engine.cpp
    unit/test_vendored.cpp
    unit/test_param_table.cpp
)
target_include_directories(mf_dsp_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/source)
target_include_directories(mf_dsp_tests SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/source/fx_shared)
target_link_libraries(mf_dsp_tests PRIVATE mf_dsp mf_compiler_settings Catch2::Catch2WithMain)

add_test(NAME mf_dsp_tests COMMAND mf_dsp_tests --reporter console)

# Generisana tabela parametara mora biti usklađena sa GUI listom
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
    add_test(NAME param_table_up_to_date
             COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/gen_params.py --check)
endif()

# Originalni CHESTITKA!/PROSTOR? fajlovi moraju biti bajt-identični (VENDORED.md)
find_program(MF_SHA256SUM sha256sum)
if(MF_SHA256SUM)
    add_test(NAME vendored_fx_unmodified
             COMMAND ${MF_SHA256SUM} --quiet -c ${PROJECT_SOURCE_DIR}/source/fx_shared/SHA256SUMS
             WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/source/fx_shared)
endif()
