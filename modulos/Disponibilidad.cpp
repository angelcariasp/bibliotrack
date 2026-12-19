#include "Disponibilidad.h"
#include "modulos/Recursividad.h"
#include <cctype>

namespace {
std::string lowerStr(const std::string& s) {
    std::string r = s;
    for (char& c : r) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return r;
}
} // namespace

ColeccionDinamica<ResumenDisponibilidadItem> Disponibilidad::construirResumen(
    const ColeccionDinamica<Ejemplar>& ejemplares,
    const ColeccionDinamica<Prestamo>& prestamos,
    FiltroDisponibilidad filtro) {

    ColeccionDinamica<EstadisticaTitulo> stats = Recursividad::agruparSolicitudesPorTitulo(prestamos);
    ColeccionDinamica<ResumenDisponibilidadItem> resultado;

    for (int i = 0; i < ejemplares.tamano(); ++i) {
        const Ejemplar& ej = ejemplares[i];
        int prestados = ej.getCantidadTotal() - ej.getCantidadDisponible();
        if (prestados < 0) prestados = 0;

        bool incluir = true;
        switch (filtro) {
            case FiltroDisponibilidad::TODOS:
                incluir = true;
                break;
            case FiltroDisponibilidad::DISPONIBLES:
                incluir = ej.isActivo() && ej.getCantidadDisponible() > 0;
                break;
            case FiltroDisponibilidad::PRESTADOS:
                incluir = prestados > 0;
                break;
            case FiltroDisponibilidad::AGOTADOS:
                incluir = ej.isActivo() && ej.getCantidadDisponible() == 0;
                break;
            case FiltroDisponibilidad::MINIMO_DISPONIBLE:
                incluir = ej.isActivo() && ej.getCantidadDisponible() <= ej.getMinimoDisponible();
                break;
        }
        if (!incluir) continue;

        int solicitudes = 0;
        for (int j = 0; j < stats.tamano(); ++j) {
            if (stats[j].codigoEjemplar == ej.getCodigo()) {
                solicitudes = stats[j].totalUnidadesPrestadas;
                break;
            }
        }

        ResumenDisponibilidadItem item;
        item.codigo = ej.getCodigo();
        item.titulo = ej.getTitulo();
        item.categoria = ej.getCategoria();
        item.cantidadTotal = ej.getCantidadTotal();
        item.cantidadDisponible = ej.getCantidadDisponible();
        item.cantidadPrestada = prestados;
        item.minimoDisponible = ej.getMinimoDisponible();
        item.valorReposicionUnitario = ej.getValorReposicion();
        item.valorInventarioTotal = ej.getValorReposicion() * ej.getCantidadTotal();
        item.vecesSolicitado = solicitudes;

        if (!ej.isActivo()) {
            item.estadoStock = "INACTIVO";
        } else if (ej.getCantidadDisponible() == 0) {
            item.estadoStock = "AGOTADO";
        } else if (ej.getCantidadDisponible() <= ej.getMinimoDisponible()) {
            item.estadoStock = "CRITICO";
        } else {
            item.estadoStock = "NORMAL";
        }

        resultado.agregar(item);
    }

    return resultado;
}

ColeccionDinamica<MovimientoRecurso> Disponibilidad::filtrarMovimientos(
    const ColeccionDinamica<MovimientoRecurso>& movimientos,
    const std::string& tipoFiltro,
    const std::string& textoBusqueda) {

    ColeccionDinamica<MovimientoRecurso> filtrados;
    std::string q = lowerStr(textoBusqueda);

    for (int i = 0; i < movimientos.tamano(); ++i) {
        const MovimientoRecurso& m = movimientos[i];
        if (!tipoFiltro.empty() && tipoFiltro != "TODOS" && m.tipo != tipoFiltro) {
            continue;
        }
        if (!q.empty()) {
            std::string combinado = lowerStr(m.codigoEjemplar + " " + m.tituloEjemplar + " " + m.referencia);
            if (combinado.find(q) == std::string::npos) continue;
        }
        filtrados.agregar(m);
    }
    return filtrados;
}
