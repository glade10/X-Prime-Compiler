# CMakeList.txt : CMake project for X', include source and define
# project specific logic here.
#

# Add source to this project's executable.
add_library (XPrimeAPI SHARED "src/xpc.cpp" "src/xpc.h"   "src/Front End/lexer.h" "src/Front End/lexer.cpp" "src/Front End/parser.h" "src/Front End/parser.cpp")
target_include_directories (XPrimeAPI PUBLIC 
	${CMAKE_CURRENT_SOURCE_DIR}
)
if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET XPrimeAPI PROPERTY CXX_STANDARD 20)
endif()

target_compile_definitions(XPrimeAPI PRIVATE X_EXPORT)
# TODO: Add tests and install targets if needed.
