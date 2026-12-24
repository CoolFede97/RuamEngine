# CMakeList.txt : CMake project for RuamEngine, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.8...4.1.0)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

# Requerido por Tomy para poder usar lsp
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Para que no se traten las warnings como errores
add_compile_options(-Wno-error=array-bounds)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
project ("RuamEngine")

# Add source to this project's executable.

add_executable(RuamEngine "RuamEngine.cpp" "RuamEngine.h")

include(FetchContent)
include(FindOpenGL)

# -----------------------------------------------------------------------------------------------------
#######################################################################################################
#######################################################################################################
# -----------------------------------------------------------------------------------------------------


# Libraries paths depending on the configuration (x86 or x64 Debug)

set(VENDOR_PATH "${CMAKE_SOURCE_DIR}/vendor")
# Not used
#if (CMAKE_SIZEOF_VOID_P EQUAL 8)
#else()
#endif()


# -----------------------------------------------------------------------------------------------------
#######################################################################################################
#######################################################################################################
# -----------------------------------------------------------------------------------------------------

# Json

FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.12.0
)
FetchContent_MakeAvailable(json)

# -----------------------------------------------------------------------------------------------------
#######################################################################################################
#######################################################################################################
# -----------------------------------------------------------------------------------------------------

# Vendor

add_library(Vendor INTERFACE)

target_include_directories(Vendor INTERFACE
 ${CMAKE_SOURCE_DIR}/vendor/GLM
 ${CMAKE_SOURCE_DIR}/vendor/stb_image
#   ${CMAKE_SOURCE_DIR}/vendor/IMGUI
)

target_compile_definitions(Vendor INTERFACE STB_IMAGE_IMPLEMENTATION)
target_compile_definitions(Vendor INTERFACE GLEW_STATIC)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# GLEW

FetchContent_Populate(
  glew
  URL https://github.com/nigels-com/glew/releases/download/glew-2.2.0/glew-2.2.0.zip
)
add_library(glew_s STATIC ${glew_SOURCE_DIR}/src/glew.c
                          ${glew_SOURCE_DIR}/src/glewinfo.c)
target_include_directories(glew_s PUBLIC ${glew_SOURCE_DIR}/include)
target_compile_definitions(
  glew_s
  PRIVATE GLEW_BUILD
  PUBLIC GLEW_STATIC)
target_link_libraries(glew_s PUBLIC OpenGL::GL)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# GLFW

#add_library(GLFW INTERFACE)
#target_link_directories(GLFW INTERFACE ${GLFW_SRC_PATH})
#target_include_directories(GLFW INTERFACE ${GLFW_INCLUDE_PATH})

#target_link_directories(Vendor INTERFACE
#    ${GLEW_SRC_PATH}
#)

set(BUILD_SHARED_LIBS OFF)
set(GLFW_BUILD_EXAMPLES OFF)
set(GLFW_BUILD_TESTS OFF)
set(GLFW_BUILD_DOCS OFF)
unset(GLFW_USE_WAYLAND CACHE)
FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.4)
FetchContent_MakeAvailable(glfw)

# set(BUILD_SHARED_LIBS ON)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# GLM

FetchContent_Populate(
  glm
  URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.zip
)
add_library(glm INTERFACE)
target_include_directories(glm INTERFACE ${glm_SOURCE_DIR})
add_library(glm::glm ALIAS glm)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# dr_libs

FetchContent_Populate(
  dr_libs
  URL		https://github.com/mackron/dr_libs/archive/refs/heads/master.zip
)
add_library(dr_libs INTERFACE)
target_include_directories(dr_libs INTERFACE ${dr_libs_SOURCE_DIR})
add_library(dr_libs::dr_libs ALIAS dr_libs)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# Assimp


FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG v6.0.2
)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 13)
  add_compile_options(-Wno-error=dangling-reference)
endif()

set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(assimp)

target_include_directories(assimp PRIVATE /usr/include/minizip)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# IMGUI

FetchContent_Declare(
    imgui
    GIT_REPOSITORY  https://github.com/ocornut/imgui.git
    GIT_TAG         v1.92.3-docking
)
FetchContent_MakeAvailable(imgui)

message("${imgui_SOURCE_DIR}")

# In order to use a library which has cpp and h files, you need to create a library (add_library) and
# give it a source path (with the cpp files).
file (GLOB IMGUI_SRC "${imgui_SOURCE_DIR}/*.cpp" "${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp" "${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp")
add_library(ImGui STATIC ${IMGUI_SRC})
# In this case, the library has #include <AnotherLibrary> in its cpp files, like GLFW or GLEW, so
# we need to indicate where those glfw.h and glew.h files are.
target_link_libraries(ImGui PUBLIC glfw glew_s)
if(UNIX AND NOT APPLE)
    find_package(X11 REQUIRED)
    target_link_libraries(ImGui PUBLIC X11::X11)
endif()
target_include_directories(ImGui PUBLIC "${imgui_SOURCE_DIR}")
# Lastly, add this new library to the function target_link_directories and also provice the path to
# the h files to the target_include_directories function

# ///////////////////////////////////////////////////////////////////////////////////////////////

# OpenAl-soft
FetchContent_Declare(
    openal-soft
    GIT_REPOSITORY https://github.com/kcat/openal-soft.git
    GIT_TAG         dc7d7054a5b4f3bec1dc23a42fd616a0847af948
    FIND_PACKAGE_ARGS NAMES OpenAl
)

set(ALSOFT_EXAMPLES         OFF)
set(ALSOFT_UTILS            OFF)
set(ALSOFT_NO_CONFIG_UTIL   ON)
FetchContent_MakeAvailable(openal-soft)


# ///////////////////////////////////////////////////////////////////////////////////////////////

# Linking
#[==========[
Not used

if (UNIX)
    target_link_libraries(Vendor INTERFACE
        glfw glew_s glm ImGui OpenGL::GL
    )
endif()
if (WIN32)
    target_link_libraries(Vendor INTERFACE
        glfw glew_s glm ImGui OpenGL::GL
    )
endif()
]==========]

target_compile_definitions(Vendor INTERFACE STB_IMAGE_IMPLEMENTATION)

target_link_libraries(Vendor INTERFACE
        glfw glew_s glm ImGui OpenGL::GL nlohmann_json::nlohmann_json dr_libs assimp
)
target_link_libraries(Vendor INTERFACE OpenAL::OpenAL)

target_include_directories(Vendor INTERFACE
    ${VENDOR_PATH}/stb_image
)

target_compile_definitions(Vendor INTERFACE GLEW_STATIC)

# -----------------------------------------------------------------------------------------------------
#######################################################################################################
#######################################################################################################
# -----------------------------------------------------------------------------------------------------


add_library(RuamCore INTERFACE)


# -----------------------------------------------------------------------------------------------------

# Rendering Elements

file (GLOB RENDERING_ELEMENTS_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Elements/*.cpp")
add_library(RenderingElements STATIC ${RENDERING_ELEMENTS_SRC})
target_link_libraries(RenderingElements PUBLIC Vendor glm Maths glfw glew_s Input Time assimp RenderingUtils Core)
target_include_directories(RenderingElements PUBLIC ${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Elements)

# Rendering Structures

file (GLOB RENDERING_STRUCTURES_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Structures/*.cpp")
add_library(RenderingStructures STATIC ${RENDERING_STRUCTURES_SRC})
target_link_libraries(RenderingStructures PUBLIC RenderingElements RenderingManagers Maths Files)
target_include_directories(RenderingStructures PUBLIC ${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Structures)

# Rendering Managers

file (GLOB RENDERING_MANAGERS_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Managers/*.cpp")
add_library(RenderingManagers STATIC ${RENDERING_MANAGERS_SRC})
target_link_libraries(RenderingManagers PUBLIC RenderingElements RenderingStructures)
target_include_directories(RenderingManagers PUBLIC ${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Managers)

# Rendering Utils

add_library(RenderingUtils INTERFACE)
target_include_directories(RenderingUtils INTERFACE ${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Utils)
target_link_libraries(RenderingUtils INTERFACE RuamUtils)

# Rendering Constants

add_library(RenderingConstants INTERFACE)
target_include_directories(RenderingConstants INTERFACE ${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Constants)

# Rendering Main

file (GLOB RENDERING_MAIN_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Main/*.cpp")
add_library(RenderingMain STATIC ${RENDERING_MAIN_SRC})
target_link_libraries(RenderingMain PUBLIC RenderingElements RenderingStructures RenderingManagers RenderingUtils RenderingConstants)
target_include_directories(RenderingMain PUBLIC ${CMAKE_SOURCE_DIR}/RuamCore/Rendering/Main)

# Rendering

add_library(Rendering INTERFACE)
target_link_libraries(Rendering INTERFACE RenderingElements RenderingStructures RenderingManagers RenderingUtils RenderingConstants)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# Maths

# -----------------------------------------------------------------------------------------------------

# Vec

file (GLOB VEC_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Maths/Vec/*.cpp")
add_library(Vec STATIC ${VEC_SRC})
target_include_directories(Vec PUBLIC ${CMAKE_SOURCE_DIR}/RuamCore/Maths/Vec)
target_link_libraries(Vec PUBLIC Vendor)

# -----------------------------------------------------------------------------------------------------

# Geometry

file (GLOB GEOMETRY_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Maths/Geometry/*.cpp")
add_library(Geometry STATIC ${GEOMETRY_SRC})
target_include_directories(Geometry PUBLIC ${CMAKE_SOURCE_DIR}/RuamCore/Maths/Geometry)
target_link_libraries(Geometry PUBLIC Vendor)

# -----------------------------------------------------------------------------------------------------

# Utilities

file (GLOB MATH_UTILITIES_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Maths/Utilities/*.cpp")
add_library(MathUtilities STATIC ${MATH_UTILITIES_SRC})
target_include_directories(MathUtilities PUBLIC ${CMAKE_SOURCE_DIR}/RuamCore/Maths/Utilities)
target_link_libraries(MathUtilities PUBLIC Vendor)

# -----------------------------------------------------------------------------------------------------

# Maths

add_library(Maths INTERFACE)
target_link_libraries(Maths INTERFACE Vec Geometry MathUtilities)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# Time

file (GLOB TIME_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Time/*.cpp")
add_library(Time STATIC ${TIME_SRC})
target_link_libraries(Time PUBLIC glfw glew_s)
target_include_directories(Time INTERFACE ${CMAKE_SOURCE_DIR}/RuamCore/Time)


# ///////////////////////////////////////////////////////////////////////////////////////////////

# Files

file (GLOB FILES_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Files/*.cpp")
add_library(Files STATIC ${FILES_SRC})
target_compile_definitions(Files PUBLIC PROJECT_ROOT_DIR="${CMAKE_SOURCE_DIR}")
target_include_directories(Files INTERFACE ${CMAKE_SOURCE_DIR}/RuamCore/Files)


# ///////////////////////////////////////////////////////////////////////////////////////////////

# Input

file (GLOB INPUT_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Input/*.cpp")
add_library(Input STATIC ${INPUT_SRC})
target_link_libraries(Input PUBLIC Rendering Maths EventSystem)
target_include_directories(Input INTERFACE ${CMAKE_SOURCE_DIR}/RuamCore/Input)


# ///////////////////////////////////////////////////////////////////////////////////////////////

# Ruam Utils

add_library(RuamUtils INTERFACE)
target_include_directories(RuamUtils INTERFACE ${CMAKE_SOURCE_DIR}/RuamCore/RuamUtils)


# ///////////////////////////////////////////////////////////////////////////////////////////////

# ECS

file (GLOB ECS_SRC CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/RuamCore/ECS/*.cpp")
file (GLOB COMPONENTS_SRC CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/RuamCore/Components/*.cpp")
file (GLOB COMPONENT_HEADER_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/assets/components/*.h")
set(GENERATED_COMPONENT_HEADER_INCLUDES "")
set(GENERATED_COMPONENT_REGISTRATIONS "")
foreach (COMPONENT_HEADER IN LISTS COMPONENT_HEADER_FILES)
  file (READ "${COMPONENT_HEADER}" COMPONENT_HEADER_CONTENTS)
  if (COMPONENT_HEADER_CONTENTS MATCHES "RUAMENGINE_GENERATED_COMPONENT: ([A-Za-z][A-Za-z0-9_]*)")
    set(GENERATED_COMPONENT_NAME "${CMAKE_MATCH_1}")
    string (APPEND GENERATED_COMPONENT_HEADER_INCLUDES "#include \"${GENERATED_COMPONENT_NAME}.h\"\n")
    string (APPEND GENERATED_COMPONENT_REGISTRATIONS
      "        ${GENERATED_COMPONENT_NAME}::${GENERATED_COMPONENT_NAME}Register();\n"
      "        Component::compiledGeneratedComponentNames.push_back(\"${GENERATED_COMPONENT_NAME}\");\n")
  endif()
endforeach()
set(GENERATED_COMPONENT_INITIALIZER "${CMAKE_CURRENT_BINARY_DIR}/GeneratedComponentsInitializer.cpp")
file (WRITE "${GENERATED_COMPONENT_INITIALIZER}"
  "#include \"ComponentsInitializer.h\"\n"
  "#include \"Component.h\"\n"
  "${GENERATED_COMPONENT_HEADER_INCLUDES}\n"
  "namespace RuamEngine\n{\n"
  "    void ComponentsInitializer::InitGeneratedComponents()\n"
  "    {\n"
  "${GENERATED_COMPONENT_REGISTRATIONS}"
  "    }\n"
  "}\n")
list (APPEND ECS_SRC "${GENERATED_COMPONENT_INITIALIZER}")
add_library(ECS STATIC ${ECS_SRC} ${COMPONENTS_SRC})
target_include_directories(ECS PUBLIC "${CMAKE_SOURCE_DIR}/RuamCore/ECS" "${CMAKE_SOURCE_DIR}/RuamCore/Components" "${CMAKE_SOURCE_DIR}/assets/components" "${CMAKE_SOURCE_DIR}")
target_link_libraries(ECS PUBLIC Serialization RuamUtils Time Core Rendering)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# Serialization

file (GLOB SERIALIZATION_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Serialization/*.cpp")
add_library(Serialization STATIC ${SERIALIZATION_SRC})
target_include_directories(Serialization PUBLIC "${CMAKE_SOURCE_DIR}/RuamCore/Serialization")
target_link_libraries(Serialization PUBLIC ECS RuamUtils Time SaveSystem)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# Physics

file (GLOB PHYSICS_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Physics/*.cpp")
add_library(Physics STATIC ${PHYSICS_SRC})
target_include_directories(Physics PUBLIC "${CMAKE_SOURCE_DIR}/RuamCore/Physics")
target_link_libraries(Physics PUBLIC ECS)


# ///////////////////////////////////////////////////////////////////////////////////////////////

# Components from assets

file (GLOB COMPONENTS_ASSETS_SRC CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/assets/components/*.cpp")
add_library(AssetsComponents STATIC ${COMPONENTS_ASSETS_SRC})
target_include_directories(AssetsComponents PUBLIC "${CMAKE_SOURCE_DIR}/assets/components")
target_link_libraries(AssetsComponents PUBLIC ECS)


# ///////////////////////////////////////////////////////////////////////////////////////////////

# Event System

file (GLOB EVENTSYSTEM_SRC "${CMAKE_SOURCE_DIR}/RuamCore/EventSystem/*.cpp")
add_library(EventSystem STATIC ${EVENTSYSTEM_SRC})
target_link_libraries(EventSystem PUBLIC Rendering Maths)
target_include_directories(EventSystem INTERFACE ${CMAKE_SOURCE_DIR}/RuamCore/EventSystem)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# SaveSystem

file (GLOB SAVE_SYSTEM_SRC "${CMAKE_SOURCE_DIR}/RuamCore/SaveSystem/*.cpp")
add_library(SaveSystem STATIC ${SAVE_SYSTEM_SRC})
target_link_libraries(SaveSystem PUBLIC ECS)
target_include_directories(SaveSystem INTERFACE ${CMAKE_SOURCE_DIR}/RuamCore/SaveSystem)

# ///////////////////////////////////////////////////////////////////////////////////////////////

# Core

file (GLOB CORE_SRC "${CMAKE_SOURCE_DIR}/RuamCore/Core/*.cpp")
add_library(Core STATIC ${CORE_SRC})
target_link_libraries(Core PUBLIC RenderingMain ECS AssetsComponents Input Time SaveSystem Maths Files RuamUtils EventSystem Serialization Physics)
target_include_directories(Core INTERFACE ${CMAKE_SOURCE_DIR}/RuamCore/Core)


# ///////////////////////////////////////////////////////////////////////////////////////////////

# Linking

target_link_libraries(RuamCore INTERFACE
  Core
)

# -----------------------------------------------------------------------------------------------------
#######################################################################################################
#######################################################################################################
# -----------------------------------------------------------------------------------------------------

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET RuamEngine PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(RuamEngine PUBLIC RuamCore)

# TODO: Add tests and install targets if needed.
