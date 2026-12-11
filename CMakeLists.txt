cmake_minimum_required(VERSION 3.20)
project(TriageProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Habilitar automatización de Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Buscar librerias
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZBAR REQUIRED IMPORTED_TARGET zbar)
find_package(Designar REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Multimedia Network)
find_package(Qt6 QUIET COMPONENTS Positioning)
if(NOT ANDROID)
    find_package(SQLite3 REQUIRED)
endif()
if(NOT ANDROID)
    find_package(OpenSSL REQUIRED)
else()
    find_package(OpenSSL QUIET)
endif()

include_directories(include/libs include)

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
    src/QrScannerWidget.cpp
    src/DialogoIngresoQr.cpp
    src/QrPacienteWidget.cpp
    src/WidgetQr.cpp
    src/LoginWidget.cpp
    src/VistaMain.cpp
    src/VistaMain.ui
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
    include/QrScannerWidget.hpp
    include/DialogoIngresoQr.hpp
    include/QrPacienteWidget.hpp
    include/WidgetQr.hpp
    include/LoginWidget.hpp
    include/VistaMain.hpp
    include/ModelosCentro.hpp
    include/FormularioPacienteWidget.hpp
    include/FlowLayout.hpp
    include/MapaSelectorWidget.hpp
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
    PkgConfig::ZBAR
    qrencode
    Designar::Designar
    Qt6::Widgets
    Qt6::Sql
    Qt6::Multimedia
    Qt6::Network
)

if(ANDROID)
    set_target_properties(TriageProject PROPERTIES
        QT_ANDROID_APP_NAME "TriageMe"
        QT_ANDROID_APP_ICON "@mipmap/ic_launcher"
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
    )
endif()

if(Qt6Positioning_FOUND)
    target_compile_definitions(TriageProject PRIVATE HAVE_QT_POSITIONING)
    target_link_libraries(TriageProject PRIVATE Qt6::Positioning)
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
        pthread
    )

    add_executable(test_motores
        tests/test_motores.cpp
        ${TRIAJE_MOTORES}
    )
    target_include_directories(test_motores PRIVATE include)
    target_link_libraries(test_motores PRIVATE Designar::Designar)
endif()