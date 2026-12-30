

add_library(
  CityHash
  config.h
  city.cc
  city.h
  citycrc.h
)

target_include_directories(CityHash PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(CityHash)    
