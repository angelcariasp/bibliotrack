#ifndef REPORTES_H
#define REPORTES_H

#include <string>
#include "modulos/ColeccionDinamica.h"

enum class TipoReporte {
    PRESTAMOS_PERIODO = 0,
    TITULOS_MAS_PRESTADOS = 1,
    DISPONIBILIDAD_CRITICA = 2,
    MULTAS_COBRADAS = 3,
    HISTORIAL_LECTORES = 4,
    VALOR_CATALOGO = 5,
    BITACORA_SISTEMA = 6
};

struct FilaReporte {
    ColeccionDinamica<std::string> celdas;
};

struct DatosReporte {
    std::string nombreArchivoBase;
    std::string titulo;
    std::string periodoDescripcion;
    ColeccionDinamica<std::string> encabezados;
    ColeccionDinamica<FilaReporte> filas;
    std::string resumenFinal;
};

class Reportes {
public:
    Reportes() = default;

    static DatosReporte generarReporte(TipoReporte tipo,
                                       const std::string& fechaInicio,
                                       const std::string& fechaFin);

    static bool exportarTXT(const DatosReporte& reporte,
                            std::string& rutaGeneradaOut,
                            std::string& errorOut);

    static bool exportarCSV(const DatosReporte& reporte,
                            std::string& rutaGeneradaOut,
                            std::string& errorOut);
};

#endif
