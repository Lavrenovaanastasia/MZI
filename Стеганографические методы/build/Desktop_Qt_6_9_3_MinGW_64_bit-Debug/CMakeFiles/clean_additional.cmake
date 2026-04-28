# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\l8_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\l8_autogen.dir\\ParseCache.txt"
  "l8_autogen"
  )
endif()
