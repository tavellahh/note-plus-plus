find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(note_tests
    note_tests.cpp
    ../src/Editor.cpp ../src/Languages.cpp ../src/Icons.cpp ../src/FindBar.cpp
    ../src/FindReplaceDialog.cpp ../src/FindInFiles.cpp ../src/ColumnDialog.cpp
    ../src/PreferencesDialog.cpp ../src/ToolBarDialog.cpp ../src/Alerts.cpp ../src/Themes.cpp ../src/Compare.cpp ../src/MainWindow.cpp
    ../resources/resources.qrc
)
target_include_directories(note_tests PRIVATE ../src)
target_compile_definitions(note_tests PRIVATE APP_VERSION="test" NOTE_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries(note_tests PRIVATE Qt6::Widgets Qt6::Svg Qt6::PrintSupport Qt6::Test scintilla lexilla)
add_test(NAME note_tests COMMAND note_tests)

# The pictures in docs/screenshots: ./build/tests/note_screenshots docs/screenshots
add_executable(note_screenshots
    screenshots.cpp
    ../src/Editor.cpp ../src/Languages.cpp ../src/Icons.cpp ../src/FindBar.cpp
    ../src/FindReplaceDialog.cpp ../src/FindInFiles.cpp ../src/ColumnDialog.cpp
    ../src/PreferencesDialog.cpp ../src/ToolBarDialog.cpp ../src/Alerts.cpp ../src/Themes.cpp ../src/Compare.cpp
    ../src/MainWindow.cpp
    ../resources/resources.qrc
)
target_include_directories(note_screenshots PRIVATE ../src)
target_compile_definitions(note_screenshots PRIVATE APP_VERSION="screenshots" NOTE_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries(note_screenshots PRIVATE Qt6::Widgets Qt6::Svg Qt6::PrintSupport Qt6::Test scintilla lexilla)
