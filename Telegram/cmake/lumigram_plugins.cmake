# This file is part of Lumigram Desktop.

# --- Rust plugin core -------------------------------------------------------
# Manifest normalization, archive parsing, permission/logger/safe-mode storage
# live in a Rust crate and are exposed to C++ through a small C ABI.
find_program(LUMIGRAM_CARGO_EXECUTABLE cargo)
if (NOT LUMIGRAM_CARGO_EXECUTABLE)
    message(FATAL_ERROR "Lumigram requires the Rust toolchain (cargo) to build the plugin core")
endif()

set(lumigram_rust_dir "${src_loc}/plugins/rust")
set(lumigram_rust_target_dir "${CMAKE_CURRENT_BINARY_DIR}/lumigram_rust")
if (WIN32)
    set(lumigram_rust_library "${lumigram_rust_target_dir}/release/lumigram_plugin_core.lib")
else()
    set(lumigram_rust_library "${lumigram_rust_target_dir}/release/liblumigram_plugin_core.a")
endif()

file(GLOB lumigram_rust_sources CONFIGURE_DEPENDS "${lumigram_rust_dir}/src/*.rs")

add_custom_command(
    OUTPUT "${lumigram_rust_library}"
    COMMAND ${CMAKE_COMMAND} -E env "CARGO_TARGET_DIR=${lumigram_rust_target_dir}"
        "${LUMIGRAM_CARGO_EXECUTABLE}" build --release
        --manifest-path "${lumigram_rust_dir}/Cargo.toml"
    DEPENDS
        "${lumigram_rust_dir}/Cargo.toml"
        "${lumigram_rust_dir}/Cargo.lock"
        ${lumigram_rust_sources}
    COMMENT "Building Lumigram Rust plugin core"
    VERBATIM
)

add_custom_target(lumigram_plugin_core_rust DEPENDS "${lumigram_rust_library}")

add_library(lumigram_plugin_core INTERFACE)
target_link_libraries(lumigram_plugin_core INTERFACE "${lumigram_rust_library}")

if (WIN32)
    target_link_libraries(lumigram_plugin_core INTERFACE
        advapi32
        bcrypt
        ntdll
        ole32
        shell32
        userenv
        ws2_32
    )
elseif (APPLE)
    target_link_libraries(lumigram_plugin_core INTERFACE
        "-framework CoreFoundation"
        "-framework Security"
    )
else()
    target_link_libraries(lumigram_plugin_core INTERFACE
        dl
        m
        pthread
    )
endif()

add_library(lumigram_plugins OBJECT)
init_non_host_target(lumigram_plugins)
add_library(lumigram::plugins ALIAS lumigram_plugins)

nice_target_sources(lumigram_plugins ${src_loc}
PRIVATE
	plugins/lumigram_plugin_api.h
	plugins/plugin_manager.h
	plugins/plugin_manager.cpp
	plugins/plugin_manifest.h
	plugins/plugin_manifest.cpp
	plugins/lumigram_core_ffi.h
	plugins/permission_manager.h
	plugins/permission_manager.cpp
	plugins/plugin_logger.h
	plugins/plugin_logger.cpp
	plugins/plugin_safe_mode.h
	plugins/plugin_safe_mode.cpp
	plugins/dev_tools.h
	plugins/dev_tools.cpp
	plugins/message_details_box.h
	plugins/message_details_box.cpp
)

target_include_directories(lumigram_plugins PUBLIC ${src_loc})
target_precompile_headers(lumigram_plugins PRIVATE $<$<COMPILE_LANGUAGE:CXX,OBJCXX>:${src_loc}/stdafx.h>)
target_compile_definitions(lumigram_plugins PRIVATE TDESKTOP_API_ID=${TDESKTOP_API_ID} TDESKTOP_API_HASH=${TDESKTOP_API_HASH})
add_dependencies(lumigram_plugins lumigram_plugin_core_rust)

target_link_libraries(lumigram_plugins PUBLIC
	lumigram_plugin_core
	tdesktop::td_ui
	tdesktop::td_mtproto
	desktop-app::lib_spellcheck
	desktop-app::lib_storage
	desktop-app::lib_tl
	desktop-app::lib_base
	desktop-app::lib_ui
)
