add_executable(loader WIN32
  main.cpp
  manual_map.cpp
  thread_spoof.cpp
  process.cpp
)
target_include_directories(loader PRIVATE ..)
target_link_libraries(loader PRIVATE ntdll psapi)
target_compile_definitions(loader PRIVATE
  _CRT_SECURE_NO_WARNINGS
  NOMINMAX
  WIN32_LEAN_AND_MEAN
  _WIN32_WINNT=0x0A00
)
set_target_properties(loader PROPERTIES OUTPUT_NAME "cs2tools_loader")
