# Builds the editing engine (Scintilla and Lexilla) and its Qt binding as static
# libraries. Both come from scintilla.org under a permissive license; the files
# themselves are left untouched in thirdparty/.

set(SCI ${CMAKE_SOURCE_DIR}/thirdparty/scintilla)
set(LEX ${CMAKE_SOURCE_DIR}/thirdparty/lexilla)

file(GLOB SCI_SOURCES ${SCI}/src/*.cxx)
file(GLOB SCI_QT_SOURCES ${SCI}/qt/ScintillaEditBase/*.cpp ${SCI}/qt/ScintillaEdit/*.cpp)

add_library(scintilla STATIC ${SCI_SOURCES} ${SCI_QT_SOURCES})
target_include_directories(scintilla PUBLIC
    ${SCI}/include ${SCI}/src ${SCI}/qt/ScintillaEditBase ${SCI}/qt/ScintillaEdit)
target_compile_definitions(scintilla PUBLIC SCINTILLA_QT=1 MAKING_LIBRARY=1)
target_link_libraries(scintilla PUBLIC Qt6::Widgets Qt6::Core5Compat)
set_target_properties(scintilla PROPERTIES AUTOMOC ON)

file(GLOB LEX_LEXERS ${LEX}/lexers/*.cxx)
file(GLOB LEX_LIB ${LEX}/lexlib/*.cxx)

add_library(lexilla STATIC ${LEX_LEXERS} ${LEX_LIB} ${LEX}/src/Lexilla.cxx)
target_include_directories(lexilla PUBLIC
    ${LEX}/include ${LEX}/lexlib ${SCI}/include)
target_compile_definitions(lexilla PRIVATE LEXILLA_STATIC)
