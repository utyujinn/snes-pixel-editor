cmake_minimum_required(VERSION 3.20)

project(ColorPaletteApp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
qt_standard_project_setup()
 
add_executable(${PROJECT_NAME}
  src/main.cpp
  src/ColorPaletteWindow.h
  src/ColorPaletteWindow.cpp
  src/ColorEditDialog.h
  src/ColorEditDialog.cpp
  src/DrawingTools.h
  src/DrawingTools.cpp
  src/DrawingCanvas.h
  src/DrawingCanvas.cpp
  src/ColorFileManager.h
  src/ColorFileManager.cpp
  src/PaletteManager.h
  src/PaletteManager.cpp
  src/InputManager.h
  src/InputManager.cpp
  src/LargeCanvasViewer.h
  src/LargeCanvasViewer.cpp
)
target_link_libraries(${PROJECT_NAME} Qt::Core Qt::Widgets)

set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "Qt.Widgets/Applications")
