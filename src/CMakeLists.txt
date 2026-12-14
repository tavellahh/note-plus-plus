set(SOURCES
    main.cpp
    Application.h Application.cpp
    MainWindow.h MainWindow.cpp
    Editor.h Editor.cpp
    FindBar.h FindBar.cpp
    Languages.h Languages.cpp
    Icons.h Icons.cpp
    FindReplaceDialog.h FindReplaceDialog.cpp
    FindInFiles.h FindInFiles.cpp
    ColumnDialog.h ColumnDialog.cpp
    PreferencesDialog.h PreferencesDialog.cpp
    ToolBarDialog.h ToolBarDialog.cpp
    Alerts.h Alerts.cpp
    Compare.h Compare.cpp
    Themes.h Themes.cpp
    ../resources/resources.qrc
)

set(APP_ICON ${CMAKE_SOURCE_DIR}/resources/NotePlusPlus.icns)
set_source_files_properties(${APP_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

# Themes contributed as files go inside the bundle, in Resources/themes.
file(GLOB THEME_FILES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/themes/*.json)
set_source_files_properties(${THEME_FILES} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/themes)

add_executable(NotePlusPlus MACOSX_BUNDLE ${SOURCES} ${APP_ICON} ${THEME_FILES})

target_compile_definitions(NotePlusPlus PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(NotePlusPlus PRIVATE Qt6::Widgets Qt6::Svg Qt6::PrintSupport scintilla lexilla)

set_target_properties(NotePlusPlus PROPERTIES
    OUTPUT_NAME "Note++"
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/resources/Info.plist.in)
