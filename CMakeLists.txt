cmake_minimum_required(VERSION 3.21)
project(CephFileRescue VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(LOGS "Compile application diagnostics" OFF)
find_package(Qt6 6.11.1 EXACT REQUIRED COMPONENTS Core Gui Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.11.1)
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")
find_path(cephIncludePath rados/librados.h REQUIRED)
find_path(guestfsIncludePath guestfs.h REQUIRED)
find_library(radosLibrary rados REQUIRED)
find_library(rbdLibrary rbd REQUIRED)
find_library(guestfsLibrary guestfs REQUIRED)
set(rescueSources
    src/ceph/cephClient.cpp src/ceph/cephClient.h
    src/filesystem/snapshotFilesystem.cpp src/filesystem/snapshotFilesystem.h
    src/session/worker.cpp src/session/worker.h
    src/session/workerClient.cpp src/session/workerClient.h
    src/session/recoveryController.cpp src/session/recoveryController.h
    src/session/recoveryActions.cpp src/session/recoveryResponses.cpp
    src/session/localOutput.cpp src/session/localOutput.h
    src/ui/fileModel.cpp src/ui/fileModel.h
    src/ui/uiText.cpp src/ui/uiText.h
    src/ui/uiFontSettings.cpp src/ui/uiFontSettings.h)
qt_add_executable(CephFileRescue src/main.cpp ${rescueSources})
set_target_properties(CephFileRescue PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
target_include_directories(CephFileRescue PRIVATE src ${cephIncludePath} ${guestfsIncludePath})
target_link_libraries(CephFileRescue PRIVATE Qt6::Core Qt6::Gui Qt6::Quick Qt6::QuickControls2
    ${radosLibrary} ${rbdLibrary} ${guestfsLibrary})
target_compile_options(CephFileRescue PRIVATE -Wall -Wextra -Wpedantic)
if(LOGS)
    target_compile_definitions(CephFileRescue PRIVATE LOGS=1)
endif()
set_source_files_properties(qml/UiTheme.qml qml/UiTypography.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(CephFileRescue URI CephFileRescue VERSION 1.0 QML_FILES
    qml/Main.qml qml/SourcePicker.qml qml/SourcePanel.qml qml/FileWorkspace.qml qml/ConnectionDialog.qml
    qml/AppButton.qml qml/AppComboBox.qml qml/AppTextField.qml qml/AppLabel.qml
    qml/UiTheme.qml qml/UiTypography.qml qml/FontSizeControl.qml qml/FontSizeSettingsPanel.qml)
qt_add_resources(CephFileRescue strings PREFIX "/" FILES lng/English.ini)
include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.11.1 EXACT REQUIRED COMPONENTS Test)
    qt_add_executable(recoveryChecks tests/recoveryChecks.cpp ${rescueSources})
    target_include_directories(recoveryChecks PRIVATE src ${cephIncludePath} ${guestfsIncludePath})
    target_link_libraries(recoveryChecks PRIVATE Qt6::Core Qt6::Gui Qt6::Test
        ${radosLibrary} ${rbdLibrary} ${guestfsLibrary})
    target_compile_options(recoveryChecks PRIVATE -Wall -Wextra -Wpedantic)
    qt_add_resources(recoveryChecks checkStrings PREFIX "/" FILES lng/English.ini)
    add_test(NAME recoveryChecks COMMAND recoveryChecks)
    set_tests_properties(recoveryChecks PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
include(GNUInstallDirs)
install(TARGETS CephFileRescue RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
