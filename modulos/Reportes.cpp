#include "Reportes.h"
#include "modulos/Archivos.h"
#include "modulos/Recursividad.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <filesystem>

namespace fs = std::filesystem;

namespace {
std::string fmtMoneda(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << v;
    return oss.str();
}

bool enRangoFecha(const std::string& fecha, const std::string& ini, const std::string& fin) {
    if (fecha.empty()) return true;
    std::string f = fecha.substr(0, 10);
    if (!ini.empty() && f < ini) return false;
    if (!fin.empty() && f > fin) return false;
    return true;
}

std::string escaparCSV(const std::string& campo) {
    bool requiereComillas = (campo.find(',') != std::string::npos ||
                             campo.find('"') != std::string::npos ||
                             campo.find('\n') != std::string::npos);
    if (!requiereComillas) return campo;
    std::string out = "\"";
    for (char c : campo) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}
} // namespace

DatosReporte Reportes::generarReporte(TipoReporte tipo,
                                      const std::string& fechaInicio,
                                      const std::string& fechaFin) {
    DatosReporte rep;
    rep.periodoDescripcion = "Desde " + fechaInicio + " hasta " + fechaFin;

    ColeccionDinamica<Ejemplar> ejemplares;
    ColeccionDinamica<Lector> lectores;
    ColeccionDinamica<Prestamo> prestamos;
    std::string e1, e2, e3;
    Archivos::cargarEjemplares(ejemplares, e1);
    Archivos::cargarLectores(lectores, e2);
    Archivos::cargarPrestamos(prestamos, e3);

    switch (tipo) {
        case TipoReporte::PRESTAMOS_PERIODO: {
            rep.nombreArchivoBase = "reporte_prestamos";
            rep.titulo = "REPORTE DE PRESTAMOS DIARIOS Y POR PERIODO";
            rep.encabezados.agregar("Comprobante");
            rep.encabezados.agregar("Lector");
            rep.encabezados.agregar("Fecha Salida");
            rep.encabezados.agregar("Vencimiento");
            rep.encabezados.agregar("Ejemplares");
            rep.encabezados.agregar("Estado");
            rep.encabezados.agregar("Mora (L.)");

            int totalPrestamos = 0;
            int totalEjemplares = 0;
            for (int i = 0; i < prestamos.tamano(); ++i) {
                const Prestamo& p = prestamos[i];
                if (!enRangoFecha(p.getFechaSalida(), fechaInicio, fechaFin)) continue;

                ++totalPrestamos;
                totalEjemplares += p.totalEjemplaresPrestados();

                FilaReporte fila;
                fila.celdas.agregar(p.getNumeroComprobante());
                fila.celdas.agregar(p.getCodigoLector() + " - " + p.getNombreLector());
                fila.celdas.agregar(p.getFechaSalida());
                fila.celdas.agregar(p.getFechaVencimiento());
                fila.celdas.agregar(std::to_string(p.totalEjemplaresPrestados()));
                fila.celdas.agregar(p.getEstadoTexto());
                fila.celdas.agregar(fmtMoneda(p.getMoraAcumulada()));
                rep.filas.agregar(fila);
            }
            rep.resumenFinal = "Total de prestamos en periodo: " + std::to_string(totalPrestamos) +
                               " | Unidades prestadas: " + std::to_string(totalEjemplares);
            break;
        }

        case TipoReporte::TITULOS_MAS_PRESTADOS: {
            rep.nombreArchivoBase = "reporte_mas_prestados";
            rep.titulo = "REPORTE DE TITULOS MAS PRESTADOS";
            rep.encabezados.agregar("Posicion");
            rep.encabezados.agregar("Codigo");
            rep.encabezados.agregar("Titulo del Ejemplar");
            rep.encabezados.agregar("Unidades Solicitadas");

            ColeccionDinamica<EstadisticaTitulo> stats =
                Recursividad::agruparSolicitudesPorTitulo(prestamos);

            for (int i = 0; i < stats.tamano() - 1; ++i) {
                for (int j = i + 1; j < stats.tamano(); ++j) {
                    if (stats[j].totalUnidadesPrestadas > stats[i].totalUnidadesPrestadas) {
                        EstadisticaTitulo tmp = stats[i];
                        stats[i] = stats[j];
                        stats[j] = tmp;
                    }
                }
            }

            for (int i = 0; i < stats.tamano(); ++i) {
                FilaReporte fila;
                fila.celdas.agregar(std::to_string(i + 1));
                fila.celdas.agregar(stats[i].codigoEjemplar);
                fila.celdas.agregar(stats[i].tituloEjemplar);
                fila.celdas.agregar(std::to_string(stats[i].totalUnidadesPrestadas));
                rep.filas.agregar(fila);
            }

            EstadisticaTitulo ganador;
            if (Recursividad::obtenerTituloMasPrestado(prestamos, ganador)) {
                rep.resumenFinal = "Titulo lider (Maximo Recursivo): " + ganador.codigoEjemplar +
                                   " - " + ganador.tituloEjemplar + " (" +
                                   std::to_string(ganador.totalUnidadesPrestadas) + " unidades)";
            } else {
                rep.resumenFinal = "Sin prestamos registrados.";
            }
            break;
        }

        case TipoReporte::DISPONIBILIDAD_CRITICA: {
            rep.nombreArchivoBase = "reporte_disponibilidad_critica";
            rep.titulo = "REPORTE DE DISPONIBILIDAD CRITICA Y AGOTADOS";
            rep.encabezados.agregar("Codigo");
            rep.encabezados.agregar("Titulo");
            rep.encabezados.agregar("Total");
            rep.encabezados.agregar("Disponible");
            rep.encabezados.agregar("Minimo Requerido");
            rep.encabezados.agregar("Condicion");

            for (int i = 0; i < ejemplares.tamano(); ++i) {
                const Ejemplar& ej = ejemplares[i];
                if (!ej.isActivo()) continue;
                if (ej.getCantidadDisponible() > ej.getMinimoDisponible()) continue;

                FilaReporte fila;
                fila.celdas.agregar(ej.getCodigo());
                fila.celdas.agregar(ej.getTitulo());
                fila.celdas.agregar(std::to_string(ej.getCantidadTotal()));
                fila.celdas.agregar(std::to_string(ej.getCantidadDisponible()));
                fila.celdas.agregar(std::to_string(ej.getMinimoDisponible()));
                fila.celdas.agregar(ej.getCantidadDisponible() == 0 ? "AGOTADO" : "EN MINIMO CRITICO");
                rep.filas.agregar(fila);
            }
            int conteoRec = Recursividad::contarDisponibilidadCritica(ejemplares);
            rep.resumenFinal = "Total de titulos en estado critico (Conteo Recursivo): " + std::to_string(conteoRec);
            break;
        }

        case TipoReporte::MULTAS_COBRADAS: {
            rep.nombreArchivoBase = "reporte_multas";
            rep.titulo = "REPORTE DE MULTAS COBRADAS Y PENDIENTES";
            rep.encabezados.agregar("Comprobante");
            rep.encabezados.agregar("Lector");
            rep.encabezados.agregar("Fecha Vencimiento");
            rep.encabezados.agregar("Monto Mora (L.)");
            rep.encabezados.agregar("Estado Cobro");

            double cobradas = 0.0;
            double pendientes = 0.0;
            for (int i = 0; i < prestamos.tamano(); ++i) {
                const Prestamo& p = prestamos[i];
                if (p.getEstado() == EstadoPrestamo::ANULADO || p.getMoraAcumulada() <= 0.0) continue;
                if (!enRangoFecha(p.getFechaSalida(), fechaInicio, fechaFin)) continue;

                if (p.isMoraPagada()) cobradas += p.getMoraAcumulada();
                else pendientes += p.getMoraAcumulada();

                FilaReporte fila;
                fila.celdas.agregar(p.getNumeroComprobante());
                fila.celdas.agregar(p.getCodigoLector() + " - " + p.getNombreLector());
                fila.celdas.agregar(p.getFechaVencimiento());
                fila.celdas.agregar(fmtMoneda(p.getMoraAcumulada()));
                fila.celdas.agregar(p.isMoraPagada() ? "COBRADA" : "PENDIENTE");
                rep.filas.agregar(fila);
            }
            rep.resumenFinal = "Multas cobradas: L. " + fmtMoneda(cobradas) +
                               " | Multas pendientes: L. " + fmtMoneda(pendientes);
            break;
        }

        case TipoReporte::HISTORIAL_LECTORES: {
            rep.nombreArchivoBase = "reporte_historial_lectores";
            rep.titulo = "REPORTE DE HISTORIAL DE LECTORES";
            rep.encabezados.agregar("Codigo");
            rep.encabezados.agregar("Identidad");
            rep.encabezados.agregar("Nombre");
            rep.encabezados.agregar("Estado");
            rep.encabezados.agregar("Prestamos");
            rep.encabezados.agregar("Mora Total (L.)");

            for (int i = 0; i < lectores.tamano(); ++i) {
                const Lector& l = lectores[i];
                int cantPres = 0;
                double moraLector = 0.0;
                for (int j = 0; j < prestamos.tamano(); ++j) {
                    if (prestamos[j].getCodigoLector() == l.getCodigo()) {
                        ++cantPres;
                        if (prestamos[j].getEstado() != EstadoPrestamo::ANULADO) {
                            moraLector += prestamos[j].getMoraAcumulada();
                        }
                    }
                }
                FilaReporte fila;
                fila.celdas.agregar(l.getCodigo());
                fila.celdas.agregar(l.getIdentidad());
                fila.celdas.agregar(l.getNombre());
                fila.celdas.agregar(l.isActivo() ? "Activo" : "Bloqueado");
                fila.celdas.agregar(std::to_string(cantPres));
                fila.celdas.agregar(fmtMoneda(moraLector));
                rep.filas.agregar(fila);
            }
            rep.resumenFinal = "Total de lectores registrados: " + std::to_string(lectores.tamano());
            break;
        }

        case TipoReporte::VALOR_CATALOGO: {
            rep.nombreArchivoBase = "reporte_valor_catalogo";
            rep.titulo = "REPORTE DE VALOR DE REPOSICION DEL CATALOGO";
            rep.encabezados.agregar("Codigo");
            rep.encabezados.agregar("Titulo");
            rep.encabezados.agregar("Categoria");
            rep.encabezados.agregar("Unidades Totales");
            rep.encabezados.agregar("Valor Unitario (L.)");
            rep.encabezados.agregar("Valor Total (L.)");

            ColeccionDinamica<Ejemplar> ordenados = ejemplares;
            Recursividad::mergeSortEjemplares(ordenados, CriterioOrdenEjemplar::POR_VALOR_REPOSICION_DESC);

            for (int i = 0; i < ordenados.tamano(); ++i) {
                const Ejemplar& ej = ordenados[i];
                if (!ej.isActivo()) continue;
                double sub = ej.getValorReposicion() * ej.getCantidadTotal();

                FilaReporte fila;
                fila.celdas.agregar(ej.getCodigo());
                fila.celdas.agregar(ej.getTitulo());
                fila.celdas.agregar(ej.getCategoria());
                fila.celdas.agregar(std::to_string(ej.getCantidadTotal()));
                fila.celdas.agregar(fmtMoneda(ej.getValorReposicion()));
                fila.celdas.agregar(fmtMoneda(sub));
                rep.filas.agregar(fila);
            }
            double sumaRec = Recursividad::sumarValorReposicionCatalogo(ejemplares, true, true);
            rep.resumenFinal = "Valor total de reposicion del catalogo activo (Sumatoria Recursiva): L. " +
                               fmtMoneda(sumaRec);
            break;
        }

        case TipoReporte::BITACORA_SISTEMA: {
            rep.nombreArchivoBase = "reporte_bitacora";
            rep.titulo = "REPORTE DE BITACORA DE AUDITORIA DEL SISTEMA";
            rep.encabezados.agregar("Registro de Evento (bitacora.txt)");

            std::string rutaBit = Archivos::rutaDatos() + "/bitacora.txt";
            std::ifstream in(rutaBit);
            std::string linea;
            int eventos = 0;
            while (std::getline(in, linea)) {
                if (linea.empty()) continue;
                FilaReporte fila;
                fila.celdas.agregar(linea);
                rep.filas.agregar(fila);
                ++eventos;
            }
            in.close();
            rep.resumenFinal = "Total de eventos en bitacora: " + std::to_string(eventos);
            break;
        }
    }

    return rep;
}

bool Reportes::exportarTXT(const DatosReporte& reporte,
                           std::string& rutaGeneradaOut,
                           std::string& errorOut) {
    Archivos::inicializarDirectorios();
    std::string ts = Archivos::obtenerFechaHoraActual();
    for (char& c : ts) {
        if (c == ':' || c == ' ' || c == '-') c = '_';
    }
    rutaGeneradaOut = Archivos::rutaReportes() + "/" + reporte.nombreArchivoBase + "_" + ts + ".txt";

    std::ofstream out(rutaGeneradaOut, std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "No se pudo crear el archivo de reporte TXT.";
        return false;
    }

    out << "====================================================================\n";
    out << "BIBLIOTRACK - " << reporte.titulo << "\n";
    out << "Generado: " << Archivos::obtenerFechaHoraActual() << "\n";
    out << "Filtro:   " << reporte.periodoDescripcion << "\n";
    out << "====================================================================\n\n";

    for (int c = 0; c < reporte.encabezados.tamano(); ++c) {
        out << reporte.encabezados[c];
        if (c + 1 < reporte.encabezados.tamano()) out << " | ";
    }
    out << "\n--------------------------------------------------------------------\n";

    for (int r = 0; r < reporte.filas.tamano(); ++r) {
        const auto& celdas = reporte.filas[r].celdas;
        for (int c = 0; c < celdas.tamano(); ++c) {
            out << celdas[c];
            if (c + 1 < celdas.tamano()) out << " | ";
        }
        out << "\n";
    }

    out << "\n====================================================================\n";
    out << reporte.resumenFinal << "\n";
    out << "====================================================================\n";

    bool ok = out.good();
    out.close();
    if (ok) {
        Archivos::registrarBitacora("REPORTES", "EXPORTAR_TXT", rutaGeneradaOut);
    }
    return ok;
}

bool Reportes::exportarCSV(const DatosReporte& reporte,
                           std::string& rutaGeneradaOut,
                           std::string& errorOut) {
    Archivos::inicializarDirectorios();
    std::string ts = Archivos::obtenerFechaHoraActual();
    for (char& c : ts) {
        if (c == ':' || c == ' ' || c == '-') c = '_';
    }
    rutaGeneradaOut = Archivos::rutaReportes() + "/" + reporte.nombreArchivoBase + "_" + ts + ".csv";

    std::ofstream out(rutaGeneradaOut, std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "No se pudo crear el archivo de reporte CSV.";
        return false;
    }

    for (int c = 0; c < reporte.encabezados.tamano(); ++c) {
        out << escaparCSV(reporte.encabezados[c]);
        if (c + 1 < reporte.encabezados.tamano()) out << ",";
    }
    out << "\n";

    for (int r = 0; r < reporte.filas.tamano(); ++r) {
        const auto& celdas = reporte.filas[r].celdas;
        for (int c = 0; c < celdas.tamano(); ++c) {
            out << escaparCSV(celdas[c]);
            if (c + 1 < celdas.tamano()) out << ",";
        }
        out << "\n";
    }

    bool ok = out.good();
    out.close();
    if (ok) {
        Archivos::registrarBitacora("REPORTES", "EXPORTAR_CSV", rutaGeneradaOut);
    }
    return ok;
}
