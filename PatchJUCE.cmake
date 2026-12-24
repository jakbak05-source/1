# Apple removed CGWindowListCreateImage from the macOS 15 SDK, which stops JUCE 7 from
# building. It only takes screenshots of other windows, and this plugin never does that.
set(file "modules/juce_gui_basics/native/juce_Windowing_mac.mm")
file(READ "${file}" code)
string(REGEX REPLACE "CGWindowListCreateImage \\(CGRectNull,[^;]*;"
  "nullptr; if (screenShot == nullptr) return {};" patched "${code}")
if(NOT patched STREQUAL code)
  file(WRITE "${file}" "${patched}")
  message(STATUS "Patched JUCE for current macOS SDKs")
endif()
