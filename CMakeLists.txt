cmake_minimum_required(VERSION 3.21)

project(apicute VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 Widgets)
find_package(yaml-cpp REQUIRED)

if(TARGET yaml-cpp::yaml-cpp)
    set(YAML_CPP_TARGET yaml-cpp::yaml-cpp)
else()
    set(YAML_CPP_TARGET yaml-cpp)
endif()

qt_standard_project_setup()

qt_add_executable(apicute
    src/main.cpp
    src/node.cpp
    src/node.h
    src/folder.cpp
    src/folder.h
    src/request.cpp
    src/request.h
    src/keyvaluemodel.cpp
    src/keyvaluemodel.h
    src/response.cpp
    src/response.h
    src/requesttreemodel.cpp
    src/requesttreemodel.h
    src/workspace.cpp
    src/workspace.h
    src/httpclient.cpp
    src/httpclient.h
    src/insomniaimporter.cpp
    src/insomniaimporter.h
    src/environment.cpp
    src/environment.h
    src/variableresolver.cpp
    src/variableresolver.h
    src/formatter.cpp
    src/formatter.h
    src/syntaxhighlighter.cpp
    src/syntaxhighlighter.h
    src/structureditem.cpp
    src/structureditem.h
    src/structuredparser.cpp
    src/structuredparser.h
    src/structuredtreemodel.cpp
    src/structuredtreemodel.h
    src/valueextractor.cpp
    src/valueextractor.h
)

qt_add_resources(apicute "qml"
    PREFIX "/"
    FILES
        qml/apicute.qml
        qml/components/AppScrollBar.qml
        qml/components/AppSplitHandle.qml
        qml/components/AppTabBar.qml
        qml/components/AppTabButton.qml
        qml/components/AuthEditor.qml
        qml/components/BodyEditor.qml
        qml/components/CodeEditor.qml
        qml/components/FolderEditor.qml
        qml/components/KeyValueEditor.qml
        qml/components/MethodLabel.qml
        qml/components/Pill.qml
        qml/components/PropertyTable.qml
        qml/components/RequestEditor.qml
        qml/components/ResponseView.qml
        qml/components/SectionBar.qml
        qml/components/SegmentedControl.qml
        qml/components/Separator.qml
        qml/components/Sidebar.qml
        qml/components/StructuredView.qml
        qml/dialogs/EnvironmentDialog.qml
        qml/dialogs/RenameDialog.qml
        qml/dialogs/SourceDialog.qml
)

target_include_directories(apicute PRIVATE src)
target_compile_definitions(apicute PRIVATE APP_VERSION="${PROJECT_VERSION}")

target_link_libraries(apicute PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    ${YAML_CPP_TARGET}
)

include(GNUInstallDirs)

install(TARGETS apicute RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES apicute.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

set(CPACK_GENERATOR "RPM")
set(CPACK_PACKAGE_NAME "apicute")
set(CPACK_PACKAGE_VENDOR "Michał Szczepaniak")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Native Qt API client")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "/usr")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-or-later")
set(CPACK_RPM_PACKAGE_GROUP "Development/Tools")
set(CPACK_RPM_PACKAGE_RELEASE "1")
set(CPACK_RPM_FILE_NAME "RPM-DEFAULT")
set(CPACK_RPM_PACKAGE_AUTOREQ ON)
set(CPACK_RPM_PACKAGE_REQUIRES "qt6-declarative-imports")
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /usr/share/applications)

include(CPack)
