cmake_minimum_required(VERSION 3.20)
project(vulkan-neural-render LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Vulkan SDK ---
find_package(Vulkan REQUIRED)
set(VULKAN_SDK_DIR "$ENV{VULKAN_SDK}")
if(NOT VULKAN_SDK_DIR AND Vulkan_INCLUDE_DIR)
    get_filename_component(VULKAN_SDK_DIR "${Vulkan_INCLUDE_DIR}" DIRECTORY)
endif()
message(STATUS "Vulkan SDK: ${VULKAN_SDK_DIR}")

# --- SDL2 (bundled in Vulkan SDK) ---
set(SDL2_DIR "${VULKAN_SDK_DIR}/cmake" CACHE PATH "SDL2 cmake config dir")
find_package(SDL2 REQUIRED CONFIG)

# --- Volk source (bundled in Vulkan SDK) ---
file(TO_CMAKE_PATH "${VULKAN_SDK_DIR}/Include/Volk/volk.h" VOLK_HEADER)
file(TO_CMAKE_PATH "${VULKAN_SDK_DIR}/Include/Volk/volk.c" VOLK_SOURCE)

# --- Sources ---
add_executable(neural_render
    src/main.cpp
    src/vulkan_engine.cpp
    src/neural_renderer.cpp
    ${VOLK_SOURCE}
)

target_compile_definitions(neural_render PRIVATE
    VK_NO_PROTOTYPES
    VMA_STATIC_VULKAN_FUNCTIONS=0
    VMA_DYNAMIC_VULKAN_FUNCTIONS=0
    NOMINMAX
    SDL_MAIN_HANDLED
)

target_include_directories(neural_render PRIVATE
    ${VULKAN_SDK_DIR}/Include
    ${VULKAN_SDK_DIR}/Include/Volk
    ${VULKAN_SDK_DIR}/Include/vma
)

target_link_libraries(neural_render PRIVATE SDL2::SDL2 SDL2::SDL2main)

# --- Shader compilation ---
set(SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
set(SHADER_OUT "${CMAKE_CURRENT_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY ${SHADER_OUT})

find_program(GLSLC glslc HINTS "${VULKAN_SDK_DIR}/Bin")

set(SHADER_SOURCES
    ${SHADER_DIR}/neural_render.comp
    ${SHADER_DIR}/fullscreen.vert
    ${SHADER_DIR}/fullscreen.frag
)

set(SHADER_SPIRV "")
foreach(SHADER ${SHADER_SOURCES})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    set(SPV_FILE "${SHADER_OUT}/${SHADER_NAME}.spv")
    add_custom_command(
        OUTPUT ${SPV_FILE}
        COMMAND ${GLSLC} ${SHADER} -o ${SPV_FILE}
        DEPENDS ${SHADER}
        COMMENT "Compiling ${SHADER_NAME}"
    )
    list(APPEND SHADER_SPIRV ${SPV_FILE})
endforeach()

add_custom_target(shaders ALL DEPENDS ${SHADER_SPIRV})
add_dependencies(neural_render shaders)

# Copy SPIR-V to exe directory
add_custom_command(TARGET neural_render POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${SHADER_OUT} $<TARGET_FILE_DIR:neural_render>/shaders
)

# Copy SDL2.dll
add_custom_command(TARGET neural_render POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${VULKAN_SDK_DIR}/Bin/SDL2.dll"
        $<TARGET_FILE_DIR:neural_render>
)
