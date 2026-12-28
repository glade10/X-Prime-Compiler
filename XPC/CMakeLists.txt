# CMakeList.txt : CMake project for X', include source and define
# project specific logic here.
#

# Add source to this project's executable.
add_executable (XPrimeCompiler "src/main.cpp")
if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET XPrimeCompiler PROPERTY CXX_STANDARD 20)
endif()
# TODO: Add tests and install targets if needed.
#add_library(XPrimeAPI SHARED IMPORTED)

#set_target_properties(XPrimeAPI PROPERTIES
#	IMPORTED_IMPLIB "${CMAKE_CURRENT_SOURCE_DIR}/../out/build/arm64-debug/X'/XPrimeAPI.lib"
#	IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/../out/build/arm64-debug/X'/XPrimeAPI.dll"
#)

target_link_libraries(XPrimeCompiler PRIVATE XPrimeAPI)

add_custom_command(TARGET XPrimeCompiler POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:XPrimeAPI>"
        "$<TARGET_FILE_DIR:XPrimeCompiler>"
)
add_custom_command(
    TARGET XPrimeCompiler POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:XPrimeCompiler>
            $<TARGET_FILE_DIR:XPrimeCompiler>/xpc${CMAKE_EXECUTABLE_SUFFIX}
    COMMENT "Creating xpc alias copy..."
)