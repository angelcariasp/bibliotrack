#include "Recursividad.h"
#include <cctype>

namespace {
std::string aMinusculas(const std::string& s) {
    std::string r = s;
    for (char& c : r) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return r;
}
} // namespace

int Recursividad::busquedaBinariaPorCodigo(const ColeccionDinamica<Ejemplar>& ejemplares,
                                           const std::string& codigoBuscado,
                                           Ejemplar& ejemplarEncontradoOut,
                                           int& llamadasRecursivasOut) {
    llamadasRecursivasOut = 0;
    if (ejemplares.estaVacia() || codigoBuscado.empty()) {
        return -1;
    }

    ColeccionDinamica<Ejemplar> copiaOrdenada = ejemplares;
    mergeSortEjemplares(copiaOrdenada, CriterioOrdenEjemplar::POR_CODIGO_ASC);

    int posOrdenada = busquedaBinariaRec(copiaOrdenada, codigoBuscado, 0,
                                         copiaOrdenada.tamano() - 1, llamadasRecursivasOut);
    if (posOrdenada >= 0) {
        ejemplarEncontradoOut = copiaOrdenada[posOrdenada];
        for (int i = 0; i < ejemplares.tamano(); ++i) {
            if (ejemplares[i].getCodigo() == codigoBuscado) return i;
        }
    }
    return -1;
}

int Recursividad::busquedaBinariaRec(const ColeccionDinamica<Ejemplar>& listaOrdenada,
                                     const std::string& codigoBuscado,
                                     int inicio, int fin, int& llamadas) {
    if (inicio > fin) {
        return -1;
    }
    ++llamadas;
    int medio = inicio + (fin - inicio) / 2;
    const std::string& codMedio = listaOrdenada[medio].getCodigo();

    if (codMedio == codigoBuscado) {
        return medio;
    }
    if (codigoBuscado < codMedio) {
        return busquedaBinariaRec(listaOrdenada, codigoBuscado, inicio, medio - 1, llamadas);
    }
    return busquedaBinariaRec(listaOrdenada, codigoBuscado, medio + 1, fin, llamadas);
}

double Recursividad::sumarValorReposicionCatalogo(const ColeccionDinamica<Ejemplar>& ejemplares,
                                                  bool multiplicarPorCantidadTotal,
                                                  bool soloActivos) {
    return sumarValorRec(ejemplares, 0, multiplicarPorCantidadTotal, soloActivos);
}

double Recursividad::sumarValorRec(const ColeccionDinamica<Ejemplar>& lista,
                                   int indice, bool multiplicarPorCantidadTotal,
                                   bool soloActivos) {
    if (indice >= lista.tamano()) {
        return 0.0;
    }

    const Ejemplar& ej = lista[indice];
    double aporte = 0.0;
    if (!soloActivos || ej.isActivo()) {
        aporte = multiplicarPorCantidadTotal
                     ? (ej.getValorReposicion() * ej.getCantidadTotal())
                     : ej.getValorReposicion();
    }
    return aporte + sumarValorRec(lista, indice + 1, multiplicarPorCantidadTotal, soloActivos);
}

int Recursividad::contarDisponibilidadCritica(const ColeccionDinamica<Ejemplar>& ejemplares) {
    return contarCriticosRec(ejemplares, 0);
}

int Recursividad::contarCriticosRec(const ColeccionDinamica<Ejemplar>& lista, int indice) {
    if (indice >= lista.tamano()) {
        return 0;
    }
    const Ejemplar& ej = lista[indice];
    int esCritico = (ej.isActivo() && ej.getCantidadDisponible() <= ej.getMinimoDisponible()) ? 1 : 0;
    return esCritico + contarCriticosRec(lista, indice + 1);
}

void Recursividad::mergeSortEjemplares(ColeccionDinamica<Ejemplar>& ejemplares,
                                       CriterioOrdenEjemplar criterio) {
    if (ejemplares.tamano() <= 1) return;
    mergeSortRec(ejemplares, 0, ejemplares.tamano() - 1, criterio);
}

bool Recursividad::compararEjemplares(const Ejemplar& a, const Ejemplar& b,
                                      CriterioOrdenEjemplar criterio) {
    switch (criterio) {
        case CriterioOrdenEjemplar::POR_CODIGO_ASC:
            return a.getCodigo() <= b.getCodigo();
        case CriterioOrdenEjemplar::POR_TITULO_ASC: {
            std::string ta = aMinusculas(a.getTitulo());
            std::string tb = aMinusculas(b.getTitulo());
            if (ta == tb) return a.getCodigo() <= b.getCodigo();
            return ta < tb;
        }
        case CriterioOrdenEjemplar::POR_VALOR_REPOSICION_DESC:
            if (a.getValorReposicion() == b.getValorReposicion())
                return a.getCodigo() <= b.getCodigo();
            return a.getValorReposicion() > b.getValorReposicion();
        case CriterioOrdenEjemplar::POR_VALOR_REPOSICION_ASC:
            if (a.getValorReposicion() == b.getValorReposicion())
                return a.getCodigo() <= b.getCodigo();
            return a.getValorReposicion() < b.getValorReposicion();
    }
    return a.getCodigo() <= b.getCodigo();
}

void Recursividad::mergeSortRec(ColeccionDinamica<Ejemplar>& lista,
                                int izquierda, int derecha,
                                CriterioOrdenEjemplar criterio) {
    if (izquierda >= derecha) {
        return;
    }
    int medio = izquierda + (derecha - izquierda) / 2;
    mergeSortRec(lista, izquierda, medio, criterio);
    mergeSortRec(lista, medio + 1, derecha, criterio);
    mezclar(lista, izquierda, medio, derecha, criterio);
}

void Recursividad::mezclar(ColeccionDinamica<Ejemplar>& lista,
                           int izquierda, int medio, int derecha,
                           CriterioOrdenEjemplar criterio) {
    int n1 = medio - izquierda + 1;
    int n2 = derecha - medio;

    ColeccionDinamica<Ejemplar> izq(n1);
    ColeccionDinamica<Ejemplar> der(n2);

    for (int i = 0; i < n1; ++i) izq.agregar(lista[izquierda + i]);
    for (int j = 0; j < n2; ++j) der.agregar(lista[medio + 1 + j]);

    int i = 0, j = 0, k = izquierda;
    while (i < n1 && j < n2) {
        if (compararEjemplares(izq[i], der[j], criterio)) {
            lista[k++] = izq[i++];
        } else {
            lista[k++] = der[j++];
        }
    }
    while (i < n1) lista[k++] = izq[i++];
    while (j < n2) lista[k++] = der[j++];
}

ColeccionDinamica<EstadisticaTitulo> Recursividad::agruparSolicitudesPorTitulo(
    const ColeccionDinamica<Prestamo>& prestamos) {
    ColeccionDinamica<EstadisticaTitulo> stats;

    for (int i = 0; i < prestamos.tamano(); ++i) {
        const Prestamo& p = prestamos[i];
        if (p.getEstado() == EstadoPrestamo::ANULADO) continue;

        const auto& dets = p.getDetalles();
        for (int j = 0; j < dets.tamano(); ++j) {
            const DetallePrestamo& d = dets[j];
            int idxExistente = -1;
            for (int k = 0; k < stats.tamano(); ++k) {
                if (stats[k].codigoEjemplar == d.codigoEjemplar) {
                    idxExistente = k;
                    break;
                }
            }
            if (idxExistente >= 0) {
                stats[idxExistente].totalUnidadesPrestadas += d.cantidadPrestada;
            } else {
                stats.agregar(EstadisticaTitulo(d.codigoEjemplar, d.tituloEjemplar, d.cantidadPrestada));
            }
        }
    }
    return stats;
}

bool Recursividad::obtenerTituloMasPrestado(const ColeccionDinamica<Prestamo>& prestamos,
                                            EstadisticaTitulo& ganadorOut) {
    ColeccionDinamica<EstadisticaTitulo> stats = agruparSolicitudesPorTitulo(prestamos);
    if (stats.estaVacia()) {
        return false;
    }
    ganadorOut = maximoPrestadoRec(stats, 0);
    return true;
}

EstadisticaTitulo Recursividad::maximoPrestadoRec(const ColeccionDinamica<EstadisticaTitulo>& stats,
                                                  int indice) {
    if (indice >= stats.tamano() - 1) {
        return stats[indice];
    }
    EstadisticaTitulo mejorDelResto = maximoPrestadoRec(stats, indice + 1);
    if (stats[indice].totalUnidadesPrestadas >= mejorDelResto.totalUnidadesPrestadas) {
        return stats[indice];
    }
    return mejorDelResto;
}
