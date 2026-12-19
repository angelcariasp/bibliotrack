cmake_minimum_required(VERSION 3.16)

project(BiblioTrack VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(PROJECT_SOURCES
    main.cpp

    modelos/Ejemplares.h
    modelos/Ejemplares.cpp
    modelos/Lectores.h
    modelos/Lectores.cpp
    modelos/Editoriales.h
    modelos/Editoriales.cpp
    modelos/Prestamos.h
    modelos/Prestamos.cpp
    modelos/Usuario.h
    modelos/Usuario.cpp

    modulos/ColeccionDinamica.h
    modulos/Disponibilidad.h
    modulos/Disponibilidad.cpp
    modulos/Archivos.h
    modulos/Archivos.cpp
    modulos/Reportes.h
    modulos/Reportes.cpp
    modulos/Recursividad.h
    modulos/Recursividad.cpp
    modulos/Seguridad.h
    modulos/Seguridad.cpp

    interfaz/VentanaLogin.h
    interfaz/VentanaLogin.cpp
    interfaz/VentanaPrincipal.h
    interfaz/VentanaPrincipal.cpp
    interfaz/VentanaEjemplares.h
    interfaz/VentanaEjemplares.cpp
    interfaz/VentanaLectores.h
    interfaz/VentanaLectores.cpp
    interfaz/VentanaEditoriales.h
    interfaz/VentanaEditoriales.cpp
    interfaz/VentanaPrestamos.h
    interfaz/VentanaPrestamos.cpp
    interfaz/VentanaDisponibilidad.h
    interfaz/VentanaDisponibilidad.cpp
    interfaz/VentanaReportes.h
    interfaz/VentanaReportes.cpp
    interfaz/VentanaUsuarios.h
    interfaz/VentanaUsuarios.cpp
    interfaz/VentanaRespaldos.h
    interfaz/VentanaRespaldos.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(BiblioTrack WIN32
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
else()
    add_executable(BiblioTrack WIN32
        ${PROJECT_SOURCES}
    )
endif()

target_include_directories(BiblioTrack PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(BiblioTrack PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(BiblioTrack)
endif()
