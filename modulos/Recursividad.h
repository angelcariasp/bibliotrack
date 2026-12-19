#ifndef RECURSIVIDAD_H
#define RECURSIVIDAD_H

#include <string>
#include "modelos/Ejemplares.h"
#include "modelos/Prestamos.h"
#include "modulos/ColeccionDinamica.h"

enum class CriterioOrdenEjemplar {
    POR_CODIGO_ASC = 0,
    POR_TITULO_ASC = 1,
    POR_VALOR_REPOSICION_DESC = 2,
    POR_VALOR_REPOSICION_ASC = 3
};

struct EstadisticaTitulo {
    std::string codigoEjemplar;
    std::string tituloEjemplar;
    int totalUnidadesPrestadas;

    EstadisticaTitulo() : totalUnidadesPrestadas(0) {}
    EstadisticaTitulo(const std::string& cod, const std::string& tit, int total)
        : codigoEjemplar(cod), tituloEjemplar(tit), totalUnidadesPrestadas(total) {}
};

class Recursividad {
public:
    Recursividad() = default;

    static int busquedaBinariaPorCodigo(const ColeccionDinamica<Ejemplar>& ejemplares,
                                        const std::string& codigoBuscado,
                                        Ejemplar& ejemplarEncontradoOut,
                                        int& llamadasRecursivasOut);

    static double sumarValorReposicionCatalogo(const ColeccionDinamica<Ejemplar>& ejemplares,
                                               bool multiplicarPorCantidadTotal = true,
                                               bool soloActivos = true);

    static int contarDisponibilidadCritica(const ColeccionDinamica<Ejemplar>& ejemplares);

    static void mergeSortEjemplares(ColeccionDinamica<Ejemplar>& ejemplares,
                                    CriterioOrdenEjemplar criterio);

    static bool obtenerTituloMasPrestado(const ColeccionDinamica<Prestamo>& prestamos,
                                         EstadisticaTitulo& ganadorOut);

    static ColeccionDinamica<EstadisticaTitulo> agruparSolicitudesPorTitulo(
        const ColeccionDinamica<Prestamo>& prestamos
    );

private:
    static int busquedaBinariaRec(const ColeccionDinamica<Ejemplar>& listaOrdenada,
                                  const std::string& codigoBuscado,
                                  int inicio, int fin, int& llamadas);

    static double sumarValorRec(const ColeccionDinamica<Ejemplar>& lista,
                                int indice, bool multiplicarPorCantidadTotal,
                                bool soloActivos);

    static int contarCriticosRec(const ColeccionDinamica<Ejemplar>& lista, int indice);

    static void mergeSortRec(ColeccionDinamica<Ejemplar>& lista,
                             int izquierda, int derecha,
                             CriterioOrdenEjemplar criterio);
    static void mezclar(ColeccionDinamica<Ejemplar>& lista,
                        int izquierda, int medio, int derecha,
                        CriterioOrdenEjemplar criterio);
    static bool compararEjemplares(const Ejemplar& a, const Ejemplar& b,
                                   CriterioOrdenEjemplar criterio);

    static EstadisticaTitulo maximoPrestadoRec(const ColeccionDinamica<EstadisticaTitulo>& stats,
                                               int indice);
};

#endif
