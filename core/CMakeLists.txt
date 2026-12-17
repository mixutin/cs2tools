set(IMGUI_SOURCES
  ${IMGUI_DIR}/imgui.cpp
  ${IMGUI_DIR}/imgui_draw.cpp
  ${IMGUI_DIR}/imgui_tables.cpp
  ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
  ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)

add_library(cs2tools_core SHARED
  dllmain.cpp
  entry.cpp
  unload.cpp
  log.cpp
  ../mem/pattern.cpp
  ../mem/vmt.cpp
  ../mem/module.cpp
  ../sdk/interfaces.cpp
  ../sdk/schema.cpp
  ../sdk/offsets.cpp
  ../sdk/entity_system.cpp
  ../sdk/view.cpp
  ../sdk/usercmd.cpp
  ../hooks/hook_manager.cpp
  ../hooks/dx11.cpp
  ../hooks/wndproc.cpp
  ../hooks/client_hooks.cpp
  ../hooks/usercmd_commit.cpp
  ../ui/config.cpp
  ../ui/menu.cpp
  ../features/esp.cpp
  ../features/aim.cpp
  ../features/visuals.cpp
  ../features/misc.cpp
  ../features/trigger.cpp
  ${IMGUI_SOURCES}
)

target_include_directories(cs2tools_core PRIVATE
  ..
  ${IMGUI_DIR}
  ${IMGUI_DIR}/backends
)

target_link_libraries(cs2tools_core PRIVATE d3d11 dxgi)

target_compile_definitions(cs2tools_core PRIVATE
  _CRT_SECURE_NO_WARNINGS
  NOMINMAX
  WIN32_LEAN_AND_MEAN
  _WIN32_WINNT=0x0A00
  CS2TOOLS_CORE
)

set_target_properties(cs2tools_core PROPERTIES
  OUTPUT_NAME "cs2tools"
  SUFFIX ".dll"
  PREFIX ""
)
