#ifndef DISPONIBILIDAD_H
#define DISPONIBILIDAD_H

#include <string>
#include "modelos/Ejemplares.h"
#include "modelos/Prestamos.h"
#include "modulos/Archivos.h"
#include "modulos/ColeccionDinamica.h"

enum class FiltroDisponibilidad {
    TODOS = 0,
    DISPONIBLES = 1,
    PRESTADOS = 2,
    AGOTADOS = 3,
    MINIMO_DISPONIBLE = 4
};

struct ResumenDisponibilidadItem {
    std::string codigo;
    std::string titulo;
    std::string categoria;
    int cantidadTotal;
    int cantidadDisponible;
    int cantidadPrestada;
    int minimoDisponible;
    double valorReposicionUnitario;
    double valorInventarioTotal;
    int vecesSolicitado;
    std::string estadoStock;
};

class Disponibilidad {
public:
    Disponibilidad() = default;

    static ColeccionDinamica<ResumenDisponibilidadItem> construirResumen(
        const ColeccionDinamica<Ejemplar>& ejemplares,
        const ColeccionDinamica<Prestamo>& prestamos,
        FiltroDisponibilidad filtro = FiltroDisponibilidad::TODOS
    );

    static ColeccionDinamica<MovimientoRecurso> filtrarMovimientos(
        const ColeccionDinamica<MovimientoRecurso>& movimientos,
        const std::string& tipoFiltro = "TODOS",
        const std::string& textoBusqueda = ""
    );
};

#endif
