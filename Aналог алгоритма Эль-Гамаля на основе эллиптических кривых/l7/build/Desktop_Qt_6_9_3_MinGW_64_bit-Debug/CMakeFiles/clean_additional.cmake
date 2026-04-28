# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\l7_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\l7_autogen.dir\\ParseCache.txt"
  "l7_autogen"
  )
endif()
