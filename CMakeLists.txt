cmake_minimum_required(VERSION 3.20)
project(TriageProject LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Habilitar automatización de Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Buscar librerias
option(TRIAGE_ENABLE_QR "Habilitar funciones QR en escritorio y Android" ON)
find_package(Designar REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Network)
find_package(Qt6 QUIET COMPONENTS Positioning)
if(TRIAGE_ENABLE_QR)
    find_package(Qt6 REQUIRED COMPONENTS Multimedia)
    include_directories(include/libs)
endif()
if(NOT ANDROID)
    find_package(Threads REQUIRED)
    find_package(SQLite3 REQUIRED)
    if(TRIAGE_ENABLE_QR)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(ZBAR REQUIRED IMPORTED_TARGET zbar)
    endif()
endif()
if(NOT ANDROID)
    find_package(OpenSSL REQUIRED)
else()
    find_package(OpenSSL QUIET)
endif()

include_directories(include)

set(TRIAJE_MOTORES
    src/BosqueTriaje.cpp
    src/GestorCentros.cpp
    src/MotorTriaje.cpp
    src/MotorEnrutamiento.cpp
)

# Cliente
qt_add_executable(TriageProject
    src/main.cpp
    src/MainWindow.cpp
    src/LoginWidget.cpp
    src/VistaMain.cpp
    src/VistaMain.ui
    src/DialogoIngresoPaciente.cpp
    src/FormularioPacienteWidget.cpp
    src/MapaSelectorWidget.cpp
    ${TRIAJE_MOTORES}
    src/ApiClient.cpp
    src/ModelosApi.cpp
    src/BarraOcupacionWidget.cpp
    src/GraficoBarrasNivelesWidget.cpp
    src/GraficoLineasTendenciasWidget.cpp
    src/FlowLayout.cpp
    src/PanelKpi3Widget.cpp
    src/PanelKpi7Widget.cpp
    include/MainWindow.hpp
    include/LoginWidget.hpp
    include/VistaMain.hpp
    include/DialogoIngresoPaciente.hpp
    include/ModelosCentro.hpp
    include/FormularioPacienteWidget.hpp
    include/FlowLayout.hpp
    include/MapaSelectorWidget.hpp
    include/UiResponsive.hpp
    include/ApiClient.hpp
    include/ModelosApi.hpp
    include/BarraOcupacionWidget.hpp
    include/GraficoBarrasNivelesWidget.hpp
    include/GraficoLineasTendenciasWidget.hpp
    include/PanelKpi3Widget.hpp
    include/PanelKpi7Widget.hpp
    recursos.qrc
)

target_link_libraries(TriageProject PRIVATE
    Designar::Designar
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
)

if(TRIAGE_ENABLE_QR)
    target_sources(TriageProject PRIVATE
        src/QrScannerWidget.cpp
        src/DialogoIngresoQr.cpp
        src/QrPacienteWidget.cpp
        src/WidgetQr.cpp
        include/libs/qrcodegen.cpp
        include/QrScannerWidget.hpp
        include/DialogoIngresoQr.hpp
        include/QrPacienteWidget.hpp
        include/WidgetQr.hpp
    )
    target_compile_definitions(TriageProject PRIVATE HAVE_QR_FEATURES)
    target_link_libraries(TriageProject PRIVATE Qt6::Multimedia)

    if(ANDROID)
        # quirc: decodificador QR portable y sin dependencias externas.
        target_sources(TriageProject PRIVATE
            third_party/quirc/quirc.c
            third_party/quirc/decode.c
            third_party/quirc/identify.c
            third_party/quirc/version_db.c
        )
        target_include_directories(TriageProject PRIVATE third_party/quirc)
        target_compile_definitions(TriageProject PRIVATE HAVE_QUIRC)
    else()
        target_compile_definitions(TriageProject PRIVATE HAVE_ZBAR)
        target_link_libraries(TriageProject PRIVATE PkgConfig::ZBAR)
    endif()
endif()

set(TRIAGE_API_URL "http://127.0.0.1:8081" CACHE STRING "URL base del API")
target_compile_definitions(TriageProject PRIVATE
    "TRIAGE_API_URL_DEFAULT=\"${TRIAGE_API_URL}\"")

if(ANDROID)
    set_target_properties(TriageProject PROPERTIES
        QT_ANDROID_APP_NAME "TriageMe"
        QT_ANDROID_APP_ICON "@mipmap/ic_launcher"
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
    )
endif()

if(APPLE AND NOT ANDROID)
    set_target_properties(TriageProject PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/cmake/macos/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "TriageMe"
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.triageme.TriageProject"
        MACOSX_BUNDLE_BUNDLE_VERSION "1"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0.0"
        MACOSX_BUNDLE_COPYRIGHT "Triforce Programmers"
    )
endif()

if(Qt6Positioning_FOUND)
    target_compile_definitions(TriageProject PRIVATE HAVE_QT_POSITIONING)
    target_link_libraries(TriageProject PRIVATE Qt6::Positioning)
endif()

if(ANDROID)
    # Plantilla Android propia (permisos de red y cleartext HTTP).
    set_property(TARGET TriageProject PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
                 "${CMAKE_CURRENT_SOURCE_DIR}/android")
endif()

if(NOT ANDROID)
    # Servidor API REST
    add_executable(triage_api
        api_server/server.cpp
    )

    target_include_directories(triage_api PRIVATE include)

    target_link_libraries(triage_api PRIVATE
        SQLite::SQLite3
        OpenSSL::Crypto
        Threads::Threads
    )

    add_executable(test_motores
        tests/test_motores.cpp
        ${TRIAJE_MOTORES}
    )
    target_include_directories(test_motores PRIVATE include)
    target_link_libraries(test_motores PRIVATE Designar::Designar)
endif()