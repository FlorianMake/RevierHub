cmake_minimum_required(VERSION 3.16)
project(RevierHub VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(QT_QML_GENERATE_QMLLS_INI ON)
find_package(Qt6 REQUIRED COMPONENTS Quick Positioning Location Network Sql)
qt_standard_project_setup(REQUIRES 6.7)
if(ANDROID)
    set(QMapLibre_DIR /home/retno/Development/maplibre-qt-prebuilt/maplibre-native-qt_v3.0.0_Qt6.7.3_Android/arm64-v8a/lib/cmake/QMapLibre)
    find_package(QMapLibre REQUIRED COMPONENTS Core Location)
endif()

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/android-build/assets/styles")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/android/assets/styles/hunting.json"
    "${CMAKE_CURRENT_BINARY_DIR}/android-build/assets/styles/hunting.json"
    COPYONLY)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/android-build/assets/database/migrations")
foreach(migration
        001_initial_schema.sql
        002_trail_point_accuracy.sql
        003_hunting_area_drafts.sql
        004_trail_density.sql
        005_trail_density_minimum_points.sql)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/database/migrations/${migration}"
        "${CMAKE_CURRENT_BINARY_DIR}/android-build/assets/database/migrations/${migration}"
        COPYONLY)
endforeach()
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/android-build/src/com/revierhub/app")
foreach(javaSource
        LocationTrackingService.java
        OrientationProvider.java
        WindowInsetsProvider.java
        ShareUtils.java)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/android/src/com/revierhub/app/${javaSource}"
        "${CMAKE_CURRENT_BINARY_DIR}/android-build/src/com/revierhub/app/${javaSource}"
        COPYONLY)
endforeach()

if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()
if(ANDROID)
    qt_add_executable(
        appRevierHub main.cpp
    )
    qt_add_qml_module(appRevierHub
        URI RevierHub
        QML_FILES Main.qml SettingsMenu.qml MapSettingsPage.qml
            PositionIndicatorsSettingsPage.qml HuntingAreasSettingsPage.qml
            TrailViewSettingsPage.qml TrailDensitySettings.qml traildensity.js
        SOURCES getlivelocation.hpp getlivelocation.cpp
        SOURCES sessionmanager.hpp sessionmanager.cpp
        SOURCES weathermanager.hpp weathermanager.cpp
        SOURCES
        SOURCES Database/databasemanager.hpp Database/databasemanager.cpp
        SOURCES Database/traildensityworker.hpp Database/traildensityworker.cpp
        SOURCES windowinsets.hpp windowinsets.cpp
        SOURCES trailmanager.hpp trailmanager.cpp
        RESOURCES resources.qrc

        RESOURCES
            Resources/Menue_draft.png
            QML_FILES
            RESOURCES Resources/Close_draft.png
                database/migrations/001_initial_schema.sql
                database/migrations/002_trail_point_accuracy.sql
                database/migrations/003_hunting_area_drafts.sql
                database/migrations/004_trail_density.sql
                database/migrations/005_trail_density_minimum_points.sql
            QML_FILES
            QML_FILES android/assets/styles/hunting.json
    )

    set_target_properties(appRevierHub PROPERTIES
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
        MACOSX_BUNDLE TRUE
        WIN32_EXECUTABLE TRUE
        QT_ANDROID_PACKAGE_NAME "com.revierhub.app"
        QT_ANDROID_VERSION_NAME "1.0.0"
        QT_ANDROID_VERSION_CODE 1
        QT_ANDROID_EXTRA_PLUGINS "/home/retno/Development/maplibre-qt-prebuilt/maplibre-native-qt_v3.0.0_Qt6.7.3_Android/arm64-v8a/plugins/geoservices"
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_EXTRA_LIBS "/home/retno/Android/Sdk/android_openssl/ssl_3/arm64-v8a/libssl_3.so;/home/retno/Android/Sdk/android_openssl/ssl_3/arm64-v8a/libcrypto_3.so"
    )
    target_link_libraries(appRevierHub
        PRIVATE Qt6::Quick
        PRIVATE Qt6::Positioning
        PRIVATE Qt6::Location
        PRIVATE Qt6::Network
        PRIVATE Qt6::Sql
        PRIVATE QMapLibre::Core
        PRIVATE QMapLibre::Location
    )
    qmaplibre_location_setup_plugins(appRevierHub)
    install(TARGETS appRevierHub
        BUNDLE DESTINATION .
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

if(NOT ANDROID)
    qt_add_executable(trailViewer
        trailviewer_main.cpp
    )
    qt_add_qml_module(trailViewer
        URI TrailViewer
        QML_FILES TrailViewer.qml
        SOURCES trailviewermodel.hpp trailviewermodel.cpp
    )
    target_link_libraries(trailViewer
        PRIVATE Qt6::Quick
        PRIVATE Qt6::Positioning
        PRIVATE Qt6::Location
    )
    set_target_properties(trailViewer PROPERTIES
        MACOSX_BUNDLE TRUE
        WIN32_EXECUTABLE TRUE
    )
    install(TARGETS trailViewer
        BUNDLE DESTINATION .
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()