cmake_minimum_required(VERSION 3.16)
project(NotepadPP-Linux VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets PrintSupport)

# --- Scintilla (real engine from Notepad++ source) ---
set(SCI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../notepad-plus-plus-src/scintilla)
if(EXISTS ${SCI_DIR}/qt/ScintillaEditBase/ScintillaEditBase.h)
    message(STATUS "Scintilla source found: ${SCI_DIR}")
    set(SCI_SOURCES
        ${SCI_DIR}/qt/ScintillaEditBase/PlatQt.cpp
        ${SCI_DIR}/qt/ScintillaEditBase/ScintillaQt.cpp
        ${SCI_DIR}/qt/ScintillaEditBase/ScintillaEditBase.cpp
        ${SCI_DIR}/src/XPM.cxx ${SCI_DIR}/src/ViewStyle.cxx ${SCI_DIR}/src/UniqueString.cxx
        ${SCI_DIR}/src/UniConversion.cxx ${SCI_DIR}/src/UndoHistory.cxx ${SCI_DIR}/src/Style.cxx
        ${SCI_DIR}/src/Selection.cxx ${SCI_DIR}/src/ScintillaBase.cxx ${SCI_DIR}/src/RunStyles.cxx
        ${SCI_DIR}/src/RESearch.cxx ${SCI_DIR}/src/PositionCache.cxx ${SCI_DIR}/src/PerLine.cxx
        ${SCI_DIR}/src/MarginView.cxx ${SCI_DIR}/src/LineMarker.cxx ${SCI_DIR}/src/KeyMap.cxx
        ${SCI_DIR}/src/Indicator.cxx ${SCI_DIR}/src/Geometry.cxx ${SCI_DIR}/src/EditView.cxx
        ${SCI_DIR}/src/Editor.cxx ${SCI_DIR}/src/EditModel.cxx ${SCI_DIR}/src/Document.cxx
        ${SCI_DIR}/src/Decoration.cxx ${SCI_DIR}/src/DBCS.cxx ${SCI_DIR}/src/ContractionState.cxx
        ${SCI_DIR}/src/CharClassify.cxx ${SCI_DIR}/src/CharacterType.cxx ${SCI_DIR}/src/CharacterCategoryMap.cxx
        ${SCI_DIR}/src/ChangeHistory.cxx ${SCI_DIR}/src/CellBuffer.cxx ${SCI_DIR}/src/CaseFolder.cxx
        ${SCI_DIR}/src/CaseConvert.cxx ${SCI_DIR}/src/CallTip.cxx ${SCI_DIR}/src/AutoComplete.cxx
    )
    add_library(ScintillaEditBase STATIC ${SCI_SOURCES}
        ${SCI_DIR}/qt/ScintillaEditBase/ScintillaEditBase.h
        ${SCI_DIR}/qt/ScintillaEditBase/ScintillaQt.h
        ${SCI_DIR}/qt/ScintillaEditBase/PlatQt.h)
    target_include_directories(ScintillaEditBase PUBLIC
        ${SCI_DIR}/qt/ScintillaEditBase ${SCI_DIR}/include ${SCI_DIR}/src)
    target_compile_definitions(ScintillaEditBase PUBLIC SCINTILLA_QT=1 MAKING_LIBRARY=1)
    target_link_libraries(ScintillaEditBase PUBLIC Qt5::Widgets)
    set_property(TARGET ScintillaEditBase PROPERTY CXX_STANDARD 20)
    set(HAVE_SCINTILLA ON)
else()
    message(STATUS "Scintilla source NOT found, building without Scintilla engine")
    set(HAVE_SCINTILLA OFF)
endif()

add_executable(notepadpp-linux
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/Editor.cpp
    src/Editor.h
    src/TabWidget.cpp
    src/TabWidget.h
    src/FindReplaceDialog.cpp
    src/FindReplaceDialog.h
    src/GoToLineDialog.cpp
    src/GoToLineDialog.h
)

target_include_directories(notepadpp-linux PRIVATE src)
target_link_libraries(notepadpp-linux PRIVATE Qt5::Widgets Qt5::PrintSupport)
# Lexilla (original lexers from Notepad++ source)
set(LEXILLA_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../notepad-plus-plus-src/lexilla)
set(LEXILLA_LIB ${LEXILLA_DIR}/bin/liblexilla.a)
set(HAVE_LEXILLA OFF)
if(EXISTS ${LEXILLA_LIB})
    set(HAVE_LEXILLA ON)
    message(STATUS "Lexilla lib found: ${LEXILLA_LIB}")
endif()

if(HAVE_SCINTILLA)
    target_link_libraries(notepadpp-linux PRIVATE ScintillaEditBase)
    target_compile_definitions(notepadpp-linux PRIVATE USE_SCINTILLA=1)
    if(HAVE_LEXILLA)
        target_include_directories(notepadpp-linux PRIVATE ${LEXILLA_DIR}/include)
        target_link_libraries(notepadpp-linux PRIVATE ${LEXILLA_LIB})
        target_compile_definitions(notepadpp-linux PRIVATE USE_LEXILLA=1)
    endif()
    set_property(TARGET notepadpp-linux PROPERTY CXX_STANDARD 20)
endif()

install(TARGETS notepadpp-linux RUNTIME DESTINATION bin)
