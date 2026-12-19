#ifndef ARCHIVOS_H
#define ARCHIVOS_H

#include <string>
#include <fstream>
#include <cstdint>
#include "modulos/ColeccionDinamica.h"
#include "modelos/Ejemplares.h"
#include "modelos/Lectores.h"
#include "modelos/Editoriales.h"
#include "modelos/Prestamos.h"

struct MovimientoRecurso {
    std::string fechaHora;
    std::string tipo;
    std::string codigoEjemplar;
    std::string tituloEjemplar;
    int cantidad;
    std::string referencia;
};

struct InfoRespaldo {
    std::string nombreArchivo;
    std::string rutaCompleta;
    std::string fechaCreacion;
    uint32_t cantidadArchivos;
    uint64_t tamanoBytes;
    bool integro;
    std::string detalleValidacion;
};

class Archivos {
public:
    Archivos();

    static std::string rutaDatos();
    static std::string rutaComprobantes();
    static std::string rutaReportes();
    static std::string rutaRespaldos();

    static bool inicializarDirectorios();
    static std::string obtenerFechaHoraActual();
    static std::string obtenerFechaActual();

    static bool registrarBitacora(const std::string& modulo, const std::string& accion, const std::string& detalle);

    static bool registrarMovimiento(const MovimientoRecurso& mov, const std::string& rutaPersonalizada = "");
    static bool cargarMovimientos(ColeccionDinamica<MovimientoRecurso>& lista, std::string& errorOut);

    static bool cargarEjemplares(ColeccionDinamica<Ejemplar>& lista, std::string& errorOut);
    static bool guardarEjemplares(const ColeccionDinamica<Ejemplar>& lista, const std::string& rutaDestino = "");

    static bool cargarLectores(ColeccionDinamica<Lector>& lista, std::string& errorOut);
    static bool guardarLectores(const ColeccionDinamica<Lector>& lista, const std::string& rutaDestino = "");

    static bool cargarEditoriales(ColeccionDinamica<Editorial>& lista, std::string& errorOut);
    static bool guardarEditoriales(const ColeccionDinamica<Editorial>& lista, const std::string& rutaDestino = "");

    static bool cargarPrestamos(ColeccionDinamica<Prestamo>& lista, std::string& errorOut);
    static bool guardarPrestamos(const ColeccionDinamica<Prestamo>& lista, const std::string& rutaDestino = "");
    static std::string generarSiguienteNumeroComprobante(const ColeccionDinamica<Prestamo>& prestamos);
    static bool generarComprobanteTXT(const Prestamo& prestamo, std::string& rutaGeneradaOut);

    static bool registrarAdquisicionAtomica(
        ColeccionDinamica<Editorial>& editoriales,
        ColeccionDinamica<Ejemplar>& ejemplares,
        const MovimientoRecurso& movimiento,
        std::string& mensajeError,
        bool simularFallo = false
    );

    static bool registrarPrestamoAtomico(
        ColeccionDinamica<Prestamo>& prestamos,
        ColeccionDinamica<Ejemplar>& ejemplares,
        const Prestamo& nuevoPrestamo,
        std::string& rutaComprobanteOut,
        std::string& mensajeError,
        bool simularFallo = false
    );

    static bool registrarDevolucionAtomica(
        ColeccionDinamica<Prestamo>& prestamos,
        ColeccionDinamica<Ejemplar>& ejemplares,
        const Prestamo& prestamoActualizado,
        const std::string& codigoEjemplarDevuelto,
        const std::string& tituloEjemplarDevuelto,
        int cantidadDevuelta,
        double moraGenerada,
        std::string& mensajeError,
        bool simularFallo = false
    );

    static bool anularPrestamoAtomico(
        ColeccionDinamica<Prestamo>& prestamos,
        ColeccionDinamica<Ejemplar>& ejemplares,
        const Prestamo& prestamoAnulado,
        std::string& mensajeError,
        bool simularFallo = false
    );

    static bool crearRespaldo(std::string& rutaRespaldoOut, std::string& mensajeError);
    static ColeccionDinamica<InfoRespaldo> listarRespaldos();
    static bool validarRespaldo(const std::string& rutaArchivo, InfoRespaldo& infoOut);
    static bool restaurarRespaldo(const std::string& rutaArchivo, std::string& mensajeError);

    static bool generarDatosInicialesPrueba(std::string& mensajeOut);

private:
    static void escribirString(std::ofstream& out, const std::string& str);
    static bool leerString(std::ifstream& in, std::string& str);
    static uint64_t calcularChecksumFNV1a(const std::string& buffer);
    static bool reemplazarArchivoSeguro(const std::string& rutaTemp, const std::string& rutaFinal);
};

#endif
