# Zajednička podešavanja kompajlera za MALFUNCTION mete (ne za JUCE i treće strane).

add_library(mf_compiler_settings INTERFACE)

if(MSVC)
    target_compile_options(mf_compiler_settings INTERFACE /W4 /permissive- /utf-8 /Zc:__cplusplus)
else()
    target_compile_options(mf_compiler_settings INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion -Wnon-virtual-dtor)
endif()

# Strožiji režim za CI: MF_WARNINGS_AS_ERRORS=ON
option(MF_WARNINGS_AS_ERRORS "Treat warnings as errors in MALFUNCTION code" OFF)
if(MF_WARNINGS_AS_ERRORS)
    if(MSVC)
        target_compile_options(mf_compiler_settings INTERFACE /WX)
    else()
        target_compile_options(mf_compiler_settings INTERFACE -Werror)
    endif()
endif()

# Sanitizeri (Linux/macOS, Debug): MF_SANITIZE=address;undefined
set(MF_SANITIZE "" CACHE STRING "Sanitizers, npr. address;undefined")
if(MF_SANITIZE AND NOT MSVC)
    string(REPLACE ";" "," _mf_san "${MF_SANITIZE}")
    target_compile_options(mf_compiler_settings INTERFACE -fsanitize=${_mf_san} -fno-omit-frame-pointer)
    target_link_options(mf_compiler_settings INTERFACE -fsanitize=${_mf_san})
endif()
