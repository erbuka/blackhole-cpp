cmake_minimum_required(VERSION 3.20)

project(BlackHole)


set(GLM_ENABLE_CXX_20 ON)
add_subdirectory(vendor/glm)

add_subdirectory(vendor/glfw)
add_subdirectory(vendor/glad)
add_subdirectory(vendor/stb)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Embed resources
# set(BL_GENERATED_RES_FILE "src/res.generated.hpp")

# file(WRITE ${BL_GENERATED_RES_FILE} "")
# file(APPEND ${BL_GENERATED_RES_FILE} "#pragma once\n")
# file(APPEND ${BL_GENERATED_RES_FILE} "#include <array>\n")
# file(APPEND ${BL_GENERATED_RES_FILE} "#include \"types.hpp\"\n")
# file(APPEND ${BL_GENERATED_RES_FILE} "namespace bl::res {\n")
# file(GLOB RES_EMBED "res/embed/*")

# message("Embedding resources")
# foreach(RF ${RES_EMBED})
#   string(REGEX MATCH "([^/]+)$" RF_NAME ${RF})
#   string(REGEX REPLACE "[\.]" "_" RF_NAME ${RF_NAME})
#   file(SIZE ${RF} RF_SIZE)
#   file(READ ${RF} RF_CONTENTS HEX)
#   string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1, " RF_CONTENTS ${RF_CONTENTS})
#   file(APPEND ${BL_GENERATED_RES_FILE} "constexpr std::array<u8, ${RF_SIZE}> ${RF_NAME} = {${RF_CONTENTS}};\n")
# endforeach()


#file(APPEND ${BL_GENERATED_RES_FILE} "}\n")


file(GLOB_RECURSE SRC_FILES "src/*.cpp" "src/*.hpp")

set(CMAKE_VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:BlackHole>")
add_executable(BlackHole ${SRC_FILES})
target_link_libraries(BlackHole glfw glad glm stb)
target_include_directories(BlackHole PRIVATE src)

add_custom_command(TARGET BlackHole POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  ${CMAKE_SOURCE_DIR}/res $<TARGET_FILE_DIR:BlackHole>/res
)




