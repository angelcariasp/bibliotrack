#include "Archivos.h"
#include <filesystem>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <cstring>

namespace fs = std::filesystem;

Archivos::Archivos() {}

std::string Archivos::rutaDatos() { return "datos"; }
std::string Archivos::rutaComprobantes() { return "datos/comprobantes"; }
std::string Archivos::rutaReportes() { return "datos/reportes"; }
std::string Archivos::rutaRespaldos() { return "datos/respaldos"; }

bool Archivos::inicializarDirectorios() {
    std::error_code ec;
    fs::create_directories(rutaDatos(), ec);
    fs::create_directories(rutaComprobantes(), ec);
    fs::create_directories(rutaReportes(), ec);
    fs::create_directories(rutaRespaldos(), ec);
    return !ec;
}

std::string Archivos::obtenerFechaHoraActual() {
    std::time_t t = std::time(nullptr);
    std::tm tmLocal{};
#ifdef _WIN32
    localtime_s(&tmLocal, &t);
#else
    localtime_r(&t, &tmLocal);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmLocal, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string Archivos::obtenerFechaActual() {
    std::time_t t = std::time(nullptr);
    std::tm tmLocal{};
#ifdef _WIN32
    localtime_s(&tmLocal, &t);
#else
    localtime_r(&t, &tmLocal);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmLocal, "%Y-%m-%d");
    return oss.str();
}

void Archivos::escribirString(std::ofstream& out, const std::string& str) {
    uint32_t len = static_cast<uint32_t>(str.size());
    out.write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0) {
        out.write(str.data(), len);
    }
}

bool Archivos::leerString(std::ifstream& in, std::string& str) {
    uint32_t len = 0;
    if (!in.read(reinterpret_cast<char*>(&len), sizeof(len))) return false;
    if (len > 1000000) return false; // Evita desbordamiento por archivo danado
    str.resize(len);
    if (len > 0 && !in.read(&str[0], len)) return false;
    return true;
}

uint64_t Archivos::calcularChecksumFNV1a(const std::string& buffer) {
    uint64_t hash = 14695981039346656037ULL;
    for (unsigned char c : buffer) {
        hash ^= static_cast<uint64_t>(c);
        hash *= 1099511628211ULL;
    }
    return hash;
}

bool Archivos::reemplazarArchivoSeguro(const std::string& rutaTemp, const std::string& rutaFinal) {
    std::error_code ec;
    if (!fs::exists(rutaTemp, ec)) return false;
    if (fs::exists(rutaFinal, ec)) {
        fs::remove(rutaFinal, ec);
        if (ec) return false;
    }
    fs::rename(rutaTemp, rutaFinal, ec);
    return !ec;
}

// ---------------------------------------------------------
// BITACORA (ios::app)
// ---------------------------------------------------------
bool Archivos::registrarBitacora(const std::string& modulo, const std::string& accion, const std::string& detalle) {
    inicializarDirectorios();
    std::ofstream out;
    out.open(rutaDatos() + "/bitacora.txt", std::ios::out | std::ios::app);
    if (!out.is_open()) return false;

    out << "[" << obtenerFechaHoraActual() << "] "
        << "[" << modulo << "] "
        << accion << ": " << detalle << "\n";
    out.close();
    return true;
}

// ---------------------------------------------------------
// MOVIMIENTOS (ios::binary)
// ---------------------------------------------------------
bool Archivos::registrarMovimiento(const MovimientoRecurso& mov, const std::string& rutaPersonalizada) {
    inicializarDirectorios();
    std::string ruta = rutaPersonalizada.empty() ? (rutaDatos() + "/movimientos.dat") : rutaPersonalizada;

    std::ofstream out;
    out.open(ruta, std::ios::binary | std::ios::app);
    if (!out.is_open()) return false;

    escribirString(out, mov.fechaHora);
    escribirString(out, mov.tipo);
    escribirString(out, mov.codigoEjemplar);
    escribirString(out, mov.tituloEjemplar);
    out.write(reinterpret_cast<const char*>(&mov.cantidad), sizeof(mov.cantidad));
    escribirString(out, mov.referencia);

    bool ok = out.good();
    out.close();
    return ok;
}

bool Archivos::cargarMovimientos(ColeccionDinamica<MovimientoRecurso>& lista, std::string& errorOut) {
    lista.limpiar();
    std::string ruta = rutaDatos() + "/movimientos.dat";
    if (!fs::exists(ruta)) return true; // Archivo aun no creado es valido

    std::ifstream in;
    in.open(ruta, std::ios::binary);
    if (!in.is_open()) {
        errorOut = "No se pudo abrir movimientos.dat";
        return false;
    }

    while (in.peek() != EOF) {
        MovimientoRecurso m;
        if (!leerString(in, m.fechaHora) ||
            !leerString(in, m.tipo) ||
            !leerString(in, m.codigoEjemplar) ||
            !leerString(in, m.tituloEjemplar) ||
            !in.read(reinterpret_cast<char*>(&m.cantidad), sizeof(m.cantidad)) ||
            !leerString(in, m.referencia)) {
            errorOut = "Archivo movimientos.dat corrupto o incompleto.";
            in.close();
            return false;
        }
        lista.agregar(m);
    }
    in.close();
    return true;
}

// ---------------------------------------------------------
// EJEMPLARES (ios::binary)
// ---------------------------------------------------------
bool Archivos::guardarEjemplares(const ColeccionDinamica<Ejemplar>& lista, const std::string& rutaDestino) {
    inicializarDirectorios();
    std::string ruta = rutaDestino.empty() ? (rutaDatos() + "/ejemplares.dat") : rutaDestino;

    std::ofstream out;
    out.open(ruta, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    const char firma[4] = {'E', 'J', 'M', '1'};
    out.write(firma, 4);
    int32_t total = lista.tamano();
    out.write(reinterpret_cast<const char*>(&total), sizeof(total));

    for (int i = 0; i < total; ++i) {
        const Ejemplar& e = lista[i];
        escribirString(out, e.getCodigo());
        escribirString(out, e.getTitulo());
        escribirString(out, e.getAutor());
        escribirString(out, e.getCategoria());
        escribirString(out, e.getIsbn());
        double valRep = e.getValorReposicion();
        int32_t cantTot = e.getCantidadTotal();
        int32_t cantDisp = e.getCantidadDisponible();
        int32_t minDisp = e.getMinimoDisponible();
        bool act = e.isActivo();

        out.write(reinterpret_cast<const char*>(&valRep), sizeof(valRep));
        out.write(reinterpret_cast<const char*>(&cantTot), sizeof(cantTot));
        out.write(reinterpret_cast<const char*>(&cantDisp), sizeof(cantDisp));
        out.write(reinterpret_cast<const char*>(&minDisp), sizeof(minDisp));
        escribirString(out, e.getCodigoEditorial());
        out.write(reinterpret_cast<const char*>(&act), sizeof(act));
    }

    bool ok = out.good();
    out.close();
    return ok;
}

bool Archivos::cargarEjemplares(ColeccionDinamica<Ejemplar>& lista, std::string& errorOut) {
    lista.limpiar();
    std::string ruta = rutaDatos() + "/ejemplares.dat";
    if (!fs::exists(ruta)) return true;

    std::ifstream in;
    in.open(ruta, std::ios::binary);
    if (!in.is_open()) {
        errorOut = "No se pudo abrir ejemplares.dat";
        return false;
    }

    char firma[4] = {0};
    int32_t total = 0;
    if (!in.read(firma, 4) || std::strncmp(firma, "EJM1", 4) != 0 ||
        !in.read(reinterpret_cast<char*>(&total), sizeof(total)) || total < 0 || total > 100000) {
        errorOut = "Encabezado invalido o archivo ejemplares.dat danado.";
        in.close();
        return false;
    }

    for (int32_t i = 0; i < total; ++i) {
        std::string cod, tit, aut, cat, isbn, codEd;
        double valRep = 0.0;
        int32_t cantTot = 0, cantDisp = 0, minDisp = 0;
        bool act = true;

        if (!leerString(in, cod) || !leerString(in, tit) || !leerString(in, aut) ||
            !leerString(in, cat) || !leerString(in, isbn) ||
            !in.read(reinterpret_cast<char*>(&valRep), sizeof(valRep)) ||
            !in.read(reinterpret_cast<char*>(&cantTot), sizeof(cantTot)) ||
            !in.read(reinterpret_cast<char*>(&cantDisp), sizeof(cantDisp)) ||
            !in.read(reinterpret_cast<char*>(&minDisp), sizeof(minDisp)) ||
            !leerString(in, codEd) ||
            !in.read(reinterpret_cast<char*>(&act), sizeof(act))) {
            errorOut = "Registro corrupto dentro de ejemplares.dat.";
            in.close();
            return false;
        }
        lista.agregar(Ejemplar(cod, tit, aut, cat, isbn, valRep, cantTot, cantDisp, minDisp, codEd, act));
    }

    in.close();
    return true;
}

// ---------------------------------------------------------
// LECTORES (ios::binary)
// ---------------------------------------------------------
bool Archivos::guardarLectores(const ColeccionDinamica<Lector>& lista, const std::string& rutaDestino) {
    inicializarDirectorios();
    std::string ruta = rutaDestino.empty() ? (rutaDatos() + "/lectores.dat") : rutaDestino;

    std::ofstream out;
    out.open(ruta, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    const char firma[4] = {'L', 'E', 'C', '1'};
    out.write(firma, 4);
    int32_t total = lista.tamano();
    out.write(reinterpret_cast<const char*>(&total), sizeof(total));

    for (int i = 0; i < total; ++i) {
        const Lector& l = lista[i];
        escribirString(out, l.getCodigo());
        escribirString(out, l.getIdentidad());
        escribirString(out, l.getNombre());
        escribirString(out, l.getTelefono());
        escribirString(out, l.getCorreo());
        bool act = l.isActivo();
        out.write(reinterpret_cast<const char*>(&act), sizeof(act));
    }

    bool ok = out.good();
    out.close();
    return ok;
}

bool Archivos::cargarLectores(ColeccionDinamica<Lector>& lista, std::string& errorOut) {
    lista.limpiar();
    std::string ruta = rutaDatos() + "/lectores.dat";
    if (!fs::exists(ruta)) return true;

    std::ifstream in;
    in.open(ruta, std::ios::binary);
    if (!in.is_open()) {
        errorOut = "No se pudo abrir lectores.dat";
        return false;
    }

    char firma[4] = {0};
    int32_t total = 0;
    if (!in.read(firma, 4) || std::strncmp(firma, "LEC1", 4) != 0 ||
        !in.read(reinterpret_cast<char*>(&total), sizeof(total)) || total < 0 || total > 100000) {
        errorOut = "Encabezado invalido o archivo lectores.dat danado.";
        in.close();
        return false;
    }

    for (int32_t i = 0; i < total; ++i) {
        std::string cod, id, nom, tel, cor;
        bool act = true;
        if (!leerString(in, cod) || !leerString(in, id) || !leerString(in, nom) ||
            !leerString(in, tel) || !leerString(in, cor) ||
            !in.read(reinterpret_cast<char*>(&act), sizeof(act))) {
            errorOut = "Registro corrupto dentro de lectores.dat.";
            in.close();
            return false;
        }
        lista.agregar(Lector(cod, id, nom, tel, cor, act));
    }

    in.close();
    return true;
}

// ---------------------------------------------------------
// EDITORIALES (ios::binary)
// ---------------------------------------------------------
bool Archivos::guardarEditoriales(const ColeccionDinamica<Editorial>& lista, const std::string& rutaDestino) {
    inicializarDirectorios();
    std::string ruta = rutaDestino.empty() ? (rutaDatos() + "/editoriales.dat") : rutaDestino;

    std::ofstream out;
    out.open(ruta, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    const char firma[4] = {'E', 'D', 'I', '1'};
    out.write(firma, 4);
    int32_t total = lista.tamano();
    out.write(reinterpret_cast<const char*>(&total), sizeof(total));

    for (int i = 0; i < total; ++i) {
        const Editorial& ed = lista[i];
        escribirString(out, ed.getCodigo());
        escribirString(out, ed.getNombre());
        escribirString(out, ed.getContacto());
        escribirString(out, ed.getTelefono());
        escribirString(out, ed.getCorreo());
        bool act = ed.isActivo();
        out.write(reinterpret_cast<const char*>(&act), sizeof(act));

        // Publicaciones asociadas
        const auto& pubs = ed.getPublicacionesAsociadas();
        int32_t numPubs = pubs.tamano();
        out.write(reinterpret_cast<const char*>(&numPubs), sizeof(numPubs));
        for (int p = 0; p < numPubs; ++p) {
            escribirString(out, pubs[p]);
        }

        // Historial de adquisiciones
        const auto& adqs = ed.getHistorialAdquisiciones();
        int32_t numAdqs = adqs.tamano();
        out.write(reinterpret_cast<const char*>(&numAdqs), sizeof(numAdqs));
        for (int a = 0; a < numAdqs; ++a) {
            escribirString(out, adqs[a].fecha);
            escribirString(out, adqs[a].codigoEjemplar);
            escribirString(out, adqs[a].tituloEjemplar);
            int32_t cant = adqs[a].cantidadAdquirida;
            double costo = adqs[a].costoUnitario;
            out.write(reinterpret_cast<const char*>(&cant), sizeof(cant));
            out.write(reinterpret_cast<const char*>(&costo), sizeof(costo));
            escribirString(out, adqs[a].observaciones);
        }
    }

    bool ok = out.good();
    out.close();
    return ok;
}

bool Archivos::cargarEditoriales(ColeccionDinamica<Editorial>& lista, std::string& errorOut) {
    lista.limpiar();
    std::string ruta = rutaDatos() + "/editoriales.dat";
    if (!fs::exists(ruta)) return true;

    std::ifstream in;
    in.open(ruta, std::ios::binary);
    if (!in.is_open()) {
        errorOut = "No se pudo abrir editoriales.dat";
        return false;
    }

    char firma[4] = {0};
    int32_t total = 0;
    if (!in.read(firma, 4) || std::strncmp(firma, "EDI1", 4) != 0 ||
        !in.read(reinterpret_cast<char*>(&total), sizeof(total)) || total < 0 || total > 100000) {
        errorOut = "Encabezado invalido o archivo editoriales.dat danado.";
        in.close();
        return false;
    }

    for (int32_t i = 0; i < total; ++i) {
        std::string cod, nom, con, tel, cor;
        bool act = true;
        if (!leerString(in, cod) || !leerString(in, nom) || !leerString(in, con) ||
            !leerString(in, tel) || !leerString(in, cor) ||
            !in.read(reinterpret_cast<char*>(&act), sizeof(act))) {
            errorOut = "Error leyendo datos de editorial en editoriales.dat.";
            in.close();
            return false;
        }

        Editorial ed(cod, nom, con, tel, cor, act);

        int32_t numPubs = 0;
        if (!in.read(reinterpret_cast<char*>(&numPubs), sizeof(numPubs)) || numPubs < 0 || numPubs > 100000) {
            errorOut = "Error leyendo asociaciones de editoriales.dat.";
            in.close();
            return false;
        }
        for (int32_t p = 0; p < numPubs; ++p) {
            std::string codEj;
            if (!leerString(in, codEj)) {
                errorOut = "Codigo de publicacion corrupto en editoriales.dat.";
                in.close();
                return false;
            }
            ed.asociarPublicacion(codEj);
        }

        int32_t numAdqs = 0;
        if (!in.read(reinterpret_cast<char*>(&numAdqs), sizeof(numAdqs)) || numAdqs < 0 || numAdqs > 100000) {
            errorOut = "Error leyendo adquisiciones de editoriales.dat.";
            in.close();
            return false;
        }
        for (int32_t a = 0; a < numAdqs; ++a) {
            RegistroAdquisicion adq;
            int32_t cant = 0;
            double costo = 0.0;
            if (!leerString(in, adq.fecha) || !leerString(in, adq.codigoEjemplar) ||
                !leerString(in, adq.tituloEjemplar) ||
                !in.read(reinterpret_cast<char*>(&cant), sizeof(cant)) ||
                !in.read(reinterpret_cast<char*>(&costo), sizeof(costo)) ||
                !leerString(in, adq.observaciones)) {
                errorOut = "Registro de adquisicion danado en editoriales.dat.";
                in.close();
                return false;
            }
            adq.cantidadAdquirida = cant;
            adq.costoUnitario = costo;
            ed.getHistorialAdquisicionesMutable().agregar(adq);
        }

        lista.agregar(ed);
    }

    in.close();
    return true;
}

// ---------------------------------------------------------
// PRESTAMOS (ios::binary + Comprobante TXT)
// ---------------------------------------------------------
bool Archivos::guardarPrestamos(const ColeccionDinamica<Prestamo>& lista, const std::string& rutaDestino) {
    inicializarDirectorios();
    std::string ruta = rutaDestino.empty() ? (rutaDatos() + "/prestamos.dat") : rutaDestino;

    std::ofstream out;
    out.open(ruta, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    const char firma[4] = {'P', 'R', 'E', '1'};
    out.write(firma, 4);
    int32_t total = lista.tamano();
    out.write(reinterpret_cast<const char*>(&total), sizeof(total));

    for (int i = 0; i < total; ++i) {
        const Prestamo& p = lista[i];
        escribirString(out, p.getNumeroComprobante());
        escribirString(out, p.getCodigoLector());
        escribirString(out, p.getNombreLector());
        escribirString(out, p.getFechaSalida());
        escribirString(out, p.getFechaVencimiento());
        escribirString(out, p.getFechaUltimaDevolucion());

        double tarifa = p.getTarifaDiariaMora();
        double mora = p.getMoraAcumulada();
        bool pagada = p.isMoraPagada();
        int32_t estadoInt = static_cast<int32_t>(p.getEstado());

        out.write(reinterpret_cast<const char*>(&tarifa), sizeof(tarifa));
        out.write(reinterpret_cast<const char*>(&mora), sizeof(mora));
        out.write(reinterpret_cast<const char*>(&pagada), sizeof(pagada));
        out.write(reinterpret_cast<const char*>(&estadoInt), sizeof(estadoInt));
        escribirString(out, p.getMotivoAnulacion());

        const auto& dets = p.getDetalles();
        int32_t numDets = dets.tamano();
        out.write(reinterpret_cast<const char*>(&numDets), sizeof(numDets));
        for (int d = 0; d < numDets; ++d) {
            escribirString(out, dets[d].codigoEjemplar);
            escribirString(out, dets[d].tituloEjemplar);
            int32_t cPrest = dets[d].cantidadPrestada;
            int32_t cDev = dets[d].cantidadDevuelta;
            double valRep = dets[d].valorReposicionUnitario;
            out.write(reinterpret_cast<const char*>(&cPrest), sizeof(cPrest));
            out.write(reinterpret_cast<const char*>(&cDev), sizeof(cDev));
            out.write(reinterpret_cast<const char*>(&valRep), sizeof(valRep));
        }
    }

    bool ok = out.good();
    out.close();
    return ok;
}

bool Archivos::cargarPrestamos(ColeccionDinamica<Prestamo>& lista, std::string& errorOut) {
    lista.limpiar();
    std::string ruta = rutaDatos() + "/prestamos.dat";
    if (!fs::exists(ruta)) return true;

    std::ifstream in;
    in.open(ruta, std::ios::binary);
    if (!in.is_open()) {
        errorOut = "No se pudo abrir prestamos.dat";
        return false;
    }

    char firma[4] = {0};
    int32_t total = 0;
    if (!in.read(firma, 4) || std::strncmp(firma, "PRE1", 4) != 0 ||
        !in.read(reinterpret_cast<char*>(&total), sizeof(total)) || total < 0 || total > 100000) {
        errorOut = "Encabezado invalido o archivo prestamos.dat danado.";
        in.close();
        return false;
    }

    for (int32_t i = 0; i < total; ++i) {
        Prestamo p;
        std::string comp, codLec, nomLec, fSal, fVen, fDev, motivo;
        double tarifa = 0.0, mora = 0.0;
        bool pagada = false;
        int32_t estadoInt = 0;

        if (!leerString(in, comp) || !leerString(in, codLec) || !leerString(in, nomLec) ||
            !leerString(in, fSal) || !leerString(in, fVen) || !leerString(in, fDev) ||
            !in.read(reinterpret_cast<char*>(&tarifa), sizeof(tarifa)) ||
            !in.read(reinterpret_cast<char*>(&mora), sizeof(mora)) ||
            !in.read(reinterpret_cast<char*>(&pagada), sizeof(pagada)) ||
            !in.read(reinterpret_cast<char*>(&estadoInt), sizeof(estadoInt)) ||
            !leerString(in, motivo)) {
            errorOut = "Encabezado de prestamo corrupto en prestamos.dat.";
            in.close();
            return false;
        }

        p.setNumeroComprobante(comp);
        p.setCodigoLector(codLec);
        p.setNombreLector(nomLec);
        p.setFechaSalida(fSal);
        p.setFechaVencimiento(fVen);
        p.setFechaUltimaDevolucion(fDev);
        p.setTarifaDiariaMora(tarifa);
        p.setMoraAcumulada(mora);
        p.setMoraPagada(pagada);
        p.setEstado(static_cast<EstadoPrestamo>(estadoInt));
        p.setMotivoAnulacion(motivo);

        int32_t numDets = 0;
        if (!in.read(reinterpret_cast<char*>(&numDets), sizeof(numDets)) || numDets < 0 || numDets > 10000) {
            errorOut = "Cantidad de detalles invalida en prestamos.dat.";
            in.close();
            return false;
        }

        for (int32_t d = 0; d < numDets; ++d) {
            DetallePrestamo det;
            int32_t cPrest = 0, cDev = 0;
            double valRep = 0.0;
            if (!leerString(in, det.codigoEjemplar) || !leerString(in, det.tituloEjemplar) ||
                !in.read(reinterpret_cast<char*>(&cPrest), sizeof(cPrest)) ||
                !in.read(reinterpret_cast<char*>(&cDev), sizeof(cDev)) ||
                !in.read(reinterpret_cast<char*>(&valRep), sizeof(valRep))) {
                errorOut = "Detalle de prestamo danado en prestamos.dat.";
                in.close();
                return false;
            }
            det.cantidadPrestada = cPrest;
            det.cantidadDevuelta = cDev;
            det.valorReposicionUnitario = valRep;
            p.getDetallesMutable().agregar(det);
        }

        lista.agregar(p);
    }

    in.close();
    return true;
}

std::string Archivos::generarSiguienteNumeroComprobante(const ColeccionDinamica<Prestamo>& prestamos) {
    int siguiente = prestamos.tamano() + 1;
    std::ostringstream oss;
    oss << "COMP-" << std::setw(5) << std::setfill('0') << siguiente;
    return oss.str();
}

bool Archivos::generarComprobanteTXT(const Prestamo& prestamo, std::string& rutaGeneradaOut) {
    inicializarDirectorios();
    rutaGeneradaOut = rutaComprobantes() + "/" + prestamo.getNumeroComprobante() + ".txt";

    std::ofstream out;
    out.open(rutaGeneradaOut, std::ios::out | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "====================================================\n";
    out << "         BIBLIOTRACK - COMPROBANTE DE PRESTAMO      \n";
    out << "====================================================\n";
    out << "Comprobante No. : " << prestamo.getNumeroComprobante() << "\n";
    out << "Lector          : " << prestamo.getCodigoLector() << " - " << prestamo.getNombreLector() << "\n";
    out << "Fecha de Salida : " << prestamo.getFechaSalida() << "\n";
    out << "Vencimiento     : " << prestamo.getFechaVencimiento() << "\n";
    out << "Tarifa Mora/Dia : L. " << std::fixed << std::setprecision(2) << prestamo.getTarifaDiariaMora() << "\n";
    out << "Estado          : " << prestamo.getEstadoTexto() << "\n";
    out << "----------------------------------------------------\n";
    out << "DETALLE DE EJEMPLARES:\n";

    const auto& dets = prestamo.getDetalles();
    for (int i = 0; i < dets.tamano(); ++i) {
        out << "  * [" << dets[i].codigoEjemplar << "] " << dets[i].tituloEjemplar
            << " | Cant: " << dets[i].cantidadPrestada
            << " | Devueltos: " << dets[i].cantidadDevuelta
            << " | Val. Rep: L. " << dets[i].valorReposicionUnitario << "\n";
    }
    out << "----------------------------------------------------\n";
    out << "Total Ejemplares Prestados : " << prestamo.totalEjemplaresPrestados() << "\n";
    out << "Valor Reposicion Total     : L. " << prestamo.valorTotalReposicion() << "\n";
    out << "Mora Acumulada             : L. " << prestamo.getMoraAcumulada()
        << (prestamo.isMoraPagada() ? " (PAGADA)" : " (PENDIENTE)") << "\n";
    out << "====================================================\n";

    out.close();
    return true;
}

// ---------------------------------------------------------
// TRANSACCIONES ATOMICAS MULTI-ARCHIVO CON ROLLBACK
// ---------------------------------------------------------
bool Archivos::registrarAdquisicionAtomica(
    ColeccionDinamica<Editorial>& editoriales,
    ColeccionDinamica<Ejemplar>& ejemplares,
    const MovimientoRecurso& movimiento,
    std::string& mensajeError,
    bool simularFallo)
{
    inicializarDirectorios();
    std::string tmpEd = rutaDatos() + "/editoriales.dat.tmp";
    std::string tmpEj = rutaDatos() + "/ejemplares.dat.tmp";

    // Fase 1: Escribir en archivos temporales
    if (!guardarEditoriales(editoriales, tmpEd)) {
        fs::remove(tmpEd);
        mensajeError = "Fallo al escribir archivo temporal de editoriales.";
        return false;
    }
    if (simularFallo || !guardarEjemplares(ejemplares, tmpEj)) {
        fs::remove(tmpEd);
        fs::remove(tmpEj);
        mensajeError = "Fallo simulado/real al guardar ejemplares. Operacion revertida sin cambios.";
        registrarBitacora("EDITORIALES", "ROLLBACK_ADQUISICION", mensajeError);
        return false;
    }

    // Fase 2: Promover temporales a archivos definitivos
    if (!reemplazarArchivoSeguro(tmpEd, rutaDatos() + "/editoriales.dat") ||
        !reemplazarArchivoSeguro(tmpEj, rutaDatos() + "/ejemplares.dat")) {
        mensajeError = "Error critico reemplazando archivos definitivos.";
        return false;
    }

    registrarMovimiento(movimiento);
    registrarBitacora("EDITORIALES", "ADQUISICION",
                      "Ejemplar " + movimiento.codigoEjemplar + " +" + std::to_string(movimiento.cantidad) +
                      " (Ref: " + movimiento.referencia + ")");
    return true;
}

bool Archivos::registrarPrestamoAtomico(
    ColeccionDinamica<Prestamo>& prestamos,
    ColeccionDinamica<Ejemplar>& ejemplares,
    const Prestamo& nuevoPrestamo,
    std::string& rutaComprobanteOut,
    std::string& mensajeError,
    bool simularFallo)
{
    inicializarDirectorios();

    // Copia de trabajo para no alterar las listas en memoria si ocurre rollback
    ColeccionDinamica<Prestamo> copiaPrestamos = prestamos;
    ColeccionDinamica<Ejemplar> copiaEjemplares = ejemplares;

    // Descontar disponibilidad en la copia
    const auto& dets = nuevoPrestamo.getDetalles();
    for (int i = 0; i < dets.tamano(); ++i) {
        bool encontrado = false;
        for (int j = 0; j < copiaEjemplares.tamano(); ++j) {
            Ejemplar* ej = copiaEjemplares.obtenerPtr(j);
            if (ej != nullptr && ej->getCodigo() == dets[i].codigoEjemplar) {
                if (!ej->reducirDisponibilidad(dets[i].cantidadPrestada)) {
                    mensajeError = "Disponibilidad insuficiente para el ejemplar: " + ej->getTitulo();
                    return false;
                }
                encontrado = true;
                break;
            }
        }
        if (!encontrado) {
            mensajeError = "Ejemplar no encontrado en catalogo: " + dets[i].codigoEjemplar;
            return false;
        }
    }

    copiaPrestamos.agregar(nuevoPrestamo);

    std::string tmpPre = rutaDatos() + "/prestamos.dat.tmp";
    std::string tmpEje = rutaDatos() + "/ejemplares.dat.tmp";

    if (!guardarPrestamos(copiaPrestamos, tmpPre)) {
        fs::remove(tmpPre);
        mensajeError = "Error escribiendo prestamos.dat.tmp.";
        return false;
    }

    if (simularFallo || !guardarEjemplares(copiaEjemplares, tmpEje)) {
        fs::remove(tmpPre);
        fs::remove(tmpEje);
        mensajeError = "Fallo al actualizar disponibilidad. Se aplico rollback: ningun dato fue alterado.";
        registrarBitacora("PRESTAMOS", "ROLLBACK_PRESTAMO", mensajeError);
        return false;
    }

    if (!reemplazarArchivoSeguro(tmpPre, rutaDatos() + "/prestamos.dat") ||
        !reemplazarArchivoSeguro(tmpEje, rutaDatos() + "/ejemplares.dat")) {
        mensajeError = "Error reemplazando archivos definitivos de prestamo.";
        return false;
    }

    // Confirmar cambios en memoria y registrar movimientos + comprobante
    prestamos = copiaPrestamos;
    ejemplares = copiaEjemplares;

    std::string ahora = obtenerFechaHoraActual();
    for (int i = 0; i < dets.tamano(); ++i) {
        MovimientoRecurso mov{ahora, "SALIDA_PRESTAMO", dets[i].codigoEjemplar,
                              dets[i].tituloEjemplar, dets[i].cantidadPrestada,
                              nuevoPrestamo.getNumeroComprobante()};
        registrarMovimiento(mov);
    }

    generarComprobanteTXT(nuevoPrestamo, rutaComprobanteOut);
    registrarBitacora("PRESTAMOS", "NUEVO_PRESTAMO",
                      nuevoPrestamo.getNumeroComprobante() + " para lector " + nuevoPrestamo.getCodigoLector());
    return true;
}

bool Archivos::registrarDevolucionAtomica(
    ColeccionDinamica<Prestamo>& prestamos,
    ColeccionDinamica<Ejemplar>& ejemplares,
    const Prestamo& prestamoActualizado,
    const std::string& codigoEjemplarDevuelto,
    const std::string& tituloEjemplarDevuelto,
    int cantidadDevuelta,
    double moraGenerada,
    std::string& mensajeError,
    bool simularFallo)
{
    ColeccionDinamica<Prestamo> copiaPrestamos = prestamos;
    ColeccionDinamica<Ejemplar> copiaEjemplares = ejemplares;

    // Actualizar prestamo en la copia
    bool prestamoHallado = false;
    for (int i = 0; i < copiaPrestamos.tamano(); ++i) {
        if (copiaPrestamos[i].getNumeroComprobante() == prestamoActualizado.getNumeroComprobante()) {
            copiaPrestamos[i] = prestamoActualizado;
            prestamoHallado = true;
            break;
        }
    }
    if (!prestamoHallado) {
        mensajeError = "Comprobante de prestamo no localizado.";
        return false;
    }

    // Restituir disponibilidad una sola vez
    for (int j = 0; j < copiaEjemplares.tamano(); ++j) {
        Ejemplar* ej = copiaEjemplares.obtenerPtr(j);
        if (ej != nullptr && ej->getCodigo() == codigoEjemplarDevuelto) {
            if (!ej->restituirDisponibilidad(cantidadDevuelta)) {
                mensajeError = "No se puede restituir mas ejemplares que el total del catalogo.";
                return false;
            }
            break;
        }
    }

    std::string tmpPre = rutaDatos() + "/prestamos.dat.tmp";
    std::string tmpEje = rutaDatos() + "/ejemplares.dat.tmp";

    if (!guardarPrestamos(copiaPrestamos, tmpPre) || simularFallo || !guardarEjemplares(copiaEjemplares, tmpEje)) {
        fs::remove(tmpPre);
        fs::remove(tmpEje);
        mensajeError = "Fallo al guardar devolucion. Se aplico rollback; disponibilidad intacta.";
        registrarBitacora("PRESTAMOS", "ROLLBACK_DEVOLUCION", mensajeError);
        return false;
    }

    reemplazarArchivoSeguro(tmpPre, rutaDatos() + "/prestamos.dat");
    reemplazarArchivoSeguro(tmpEje, rutaDatos() + "/ejemplares.dat");

    prestamos = copiaPrestamos;
    ejemplares = copiaEjemplares;

    MovimientoRecurso mov{obtenerFechaHoraActual(), "RETORNO_DEVOLUCION",
                          codigoEjemplarDevuelto, tituloEjemplarDevuelto,
                          cantidadDevuelta, prestamoActualizado.getNumeroComprobante()};
    registrarMovimiento(mov);

    std::string rutaDummy;
    generarComprobanteTXT(prestamoActualizado, rutaDummy);
    registrarBitacora("PRESTAMOS", "DEVOLUCION",
                      prestamoActualizado.getNumeroComprobante() + " Ejemplar: " + codigoEjemplarDevuelto +
                      " Cant: " + std::to_string(cantidadDevuelta) +
                      " Mora: L." + std::to_string(moraGenerada));
    return true;
}

bool Archivos::anularPrestamoAtomico(
    ColeccionDinamica<Prestamo>& prestamos,
    ColeccionDinamica<Ejemplar>& ejemplares,
    const Prestamo& prestamoAnulado,
    std::string& mensajeError,
    bool simularFallo)
{
    ColeccionDinamica<Prestamo> copiaPrestamos = prestamos;
    ColeccionDinamica<Ejemplar> copiaEjemplares = ejemplares;

    for (int i = 0; i < copiaPrestamos.tamano(); ++i) {
        if (copiaPrestamos[i].getNumeroComprobante() == prestamoAnulado.getNumeroComprobante()) {
            copiaPrestamos[i] = prestamoAnulado;
            break;
        }
    }

    // Restituir unicamente los ejemplares que aun estaban pendientes de devolver
    const auto& dets = prestamoAnulado.getDetalles();
    for (int d = 0; d < dets.tamano(); ++d) {
        int pendientes = dets[d].pendientesPorDevolver();
        if (pendientes > 0) {
            for (int j = 0; j < copiaEjemplares.tamano(); ++j) {
                Ejemplar* ej = copiaEjemplares.obtenerPtr(j);
                if (ej != nullptr && ej->getCodigo() == dets[d].codigoEjemplar) {
                    ej->restituirDisponibilidad(pendientes);
                    break;
                }
            }
        }
    }

    std::string tmpPre = rutaDatos() + "/prestamos.dat.tmp";
    std::string tmpEje = rutaDatos() + "/ejemplares.dat.tmp";

    if (!guardarPrestamos(copiaPrestamos, tmpPre) || simularFallo || !guardarEjemplares(copiaEjemplares, tmpEje)) {
        fs::remove(tmpPre);
        fs::remove(tmpEje);
        mensajeError = "Fallo al anular prestamo. Rollback ejecutado correctamente.";
        return false;
    }

    reemplazarArchivoSeguro(tmpPre, rutaDatos() + "/prestamos.dat");
    reemplazarArchivoSeguro(tmpEje, rutaDatos() + "/ejemplares.dat");

    prestamos = copiaPrestamos;
    ejemplares = copiaEjemplares;

    std::string ahora = obtenerFechaHoraActual();
    for (int d = 0; d < dets.tamano(); ++d) {
        int pendientes = dets[d].pendientesPorDevolver();
        if (pendientes > 0) {
            MovimientoRecurso mov{ahora, "REVERSION_ANULACION",
                                  dets[d].codigoEjemplar, dets[d].tituloEjemplar,
                                  pendientes, prestamoAnulado.getNumeroComprobante()};
            registrarMovimiento(mov);
        }
    }

    std::string rutaDummy;
    generarComprobanteTXT(prestamoAnulado, rutaDummy);
    registrarBitacora("PRESTAMOS", "ANULACION_AUTORIZADA",
                      prestamoAnulado.getNumeroComprobante() + " Motivo: " + prestamoAnulado.getMotivoAnulacion());
    return true;
}

// ---------------------------------------------------------
// RESPALDOS CON VALIDACION DE INTEGRIDAD (FNV-1a + FIRMA)
// ---------------------------------------------------------
bool Archivos::crearRespaldo(std::string& rutaRespaldoOut, std::string& mensajeError) {
    inicializarDirectorios();

    const char* archivosRespaldar[] = {
        "usuarios.dat",
        "ejemplares.dat",
        "lectores.dat",
        "editoriales.dat",
        "prestamos.dat",
        "movimientos.dat",
        "bitacora.txt"
    };

    // Construir payload serializado en memoria
    std::ostringstream payloadStream(std::ios::binary);
    uint32_t cantidadIncluidos = 0;

    for (const char* nombre : archivosRespaldar) {
        std::string rutaOrigen = rutaDatos() + "/" + nombre;
        if (!fs::exists(rutaOrigen)) continue;

        std::ifstream in(rutaOrigen, std::ios::binary);
        if (!in.is_open()) continue;

        std::string contenido((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();

        uint32_t lenNombre = static_cast<uint32_t>(std::strlen(nombre));
        uint64_t lenContenido = static_cast<uint64_t>(contenido.size());

        payloadStream.write(reinterpret_cast<const char*>(&lenNombre), sizeof(lenNombre));
        payloadStream.write(nombre, lenNombre);
        payloadStream.write(reinterpret_cast<const char*>(&lenContenido), sizeof(lenContenido));
        if (lenContenido > 0) {
            payloadStream.write(contenido.data(), lenContenido);
        }
        ++cantidadIncluidos;
    }

    if (cantidadIncluidos == 0) {
        mensajeError = "No existen archivos de datos activos en datos/ para respaldar.";
        return false;
    }

    std::string payload = payloadStream.str();
    uint64_t checksum = calcularChecksumFNV1a(payload);
    uint64_t tamanoPayload = static_cast<uint64_t>(payload.size());
    std::string fechaStr = obtenerFechaHoraActual();

    // Generar nombre unico con marca de tiempo
    std::time_t t = std::time(nullptr);
    std::tm tmLocal{};
#ifdef _WIN32
    localtime_s(&tmLocal, &t);
#else
    localtime_r(&t, &tmLocal);
#endif
    std::ostringstream nombreOss;
    nombreOss << rutaRespaldos() << "/respaldo_" << std::put_time(&tmLocal, "%Y%m%d_%H%M%S") << ".bak";
    rutaRespaldoOut = nombreOss.str();

    std::ofstream out(rutaRespaldoOut, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        mensajeError = "No se pudo crear el archivo de respaldo en disco.";
        return false;
    }

    const char magic[8] = {'B', 'T', 'R', 'K', 'B', 'A', 'K', '1'};
    out.write(magic, 8);
    escribirString(out, fechaStr);
    out.write(reinterpret_cast<const char*>(&cantidadIncluidos), sizeof(cantidadIncluidos));
    out.write(reinterpret_cast<const char*>(&tamanoPayload), sizeof(tamanoPayload));
    out.write(reinterpret_cast<const char*>(&checksum), sizeof(checksum));
    out.write(payload.data(), payload.size());

    bool ok = out.good();
    out.close();

    if (!ok) {
        fs::remove(rutaRespaldoOut);
        mensajeError = "Error de escritura al generar el respaldo.";
        return false;
    }

    registrarBitacora("RESPALDOS", "CREAR_RESPALDO", rutaRespaldoOut);
    return true;
}

bool Archivos::validarRespaldo(const std::string& rutaArchivo, InfoRespaldo& infoOut) {
    infoOut.rutaCompleta = rutaArchivo;
    infoOut.nombreArchivo = fs::path(rutaArchivo).filename().string();
    infoOut.integro = false;
    infoOut.cantidadArchivos = 0;
    infoOut.tamanoBytes = 0;

    std::error_code ec;
    if (!fs::exists(rutaArchivo, ec)) {
        infoOut.detalleValidacion = "Archivo no encontrado.";
        return false;
    }
    infoOut.tamanoBytes = fs::file_size(rutaArchivo, ec);

    std::ifstream in(rutaArchivo, std::ios::binary);
    if (!in.is_open()) {
        infoOut.detalleValidacion = "No se puede abrir el archivo.";
        return false;
    }

    char magic[8] = {0};
    if (!in.read(magic, 8) || std::strncmp(magic, "BTRKBAK1", 8) != 0) {
        infoOut.detalleValidacion = "Formato invalido: firma magica BTRKBAK1 ausente o alterada.";
        in.close();
        return false;
    }

    if (!leerString(in, infoOut.fechaCreacion)) {
        infoOut.detalleValidacion = "Encabezado de fecha danado.";
        in.close();
        return false;
    }

    uint32_t cantArchivos = 0;
    uint64_t tamPayload = 0;
    uint64_t checksumGuardado = 0;

    if (!in.read(reinterpret_cast<char*>(&cantArchivos), sizeof(cantArchivos)) ||
        !in.read(reinterpret_cast<char*>(&tamPayload), sizeof(tamPayload)) ||
        !in.read(reinterpret_cast<char*>(&checksumGuardado), sizeof(checksumGuardado))) {
        infoOut.detalleValidacion = "Metadatos de integridad incompletos.";
        in.close();
        return false;
    }

    if (cantArchivos == 0 || cantArchivos > 50 || tamPayload > 500000000ULL) {
        infoOut.detalleValidacion = "Valores de metadatos fuera de rango permitido.";
        in.close();
        return false;
    }

    std::string payload;
    payload.resize(static_cast<size_t>(tamPayload));
    if (!in.read(&payload[0], static_cast<std::streamsize>(tamPayload))) {
        infoOut.detalleValidacion = "Archivo truncado: tamano real menor al esperado.";
        in.close();
        return false;
    }

    // Verificar que no haya bytes basura extra
    if (in.peek() != EOF) {
        infoOut.detalleValidacion = "Archivo alterado: bytes adicionales detectados tras el cierre.";
        in.close();
        return false;
    }
    in.close();

    uint64_t checksumCalculado = calcularChecksumFNV1a(payload);
    if (checksumCalculado != checksumGuardado) {
        infoOut.detalleValidacion = "Fallo de checksum FNV-1a: el contenido fue corrompido o modificado.";
        return false;
    }

    infoOut.cantidadArchivos = cantArchivos;
    infoOut.integro = true;
    infoOut.detalleValidacion = "Integridad verificada (Firma BTRKBAK1 + Checksum FNV-1a OK).";
    return true;
}

ColeccionDinamica<InfoRespaldo> Archivos::listarRespaldos() {
    inicializarDirectorios();
    ColeccionDinamica<InfoRespaldo> lista;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(rutaRespaldos(), ec)) {
        if (entry.is_regular_file() && entry.path().extension() == ".bak") {
            InfoRespaldo info;
            validarRespaldo(entry.path().string(), info);
            lista.agregar(info);
        }
    }
    return lista;
}

bool Archivos::restaurarRespaldo(const std::string& rutaArchivo, std::string& mensajeError) {
    InfoRespaldo info;
    if (!validarRespaldo(rutaArchivo, info)) {
        mensajeError = "Restauracion abortada por seguridad: " + info.detalleValidacion;
        registrarBitacora("RESPALDOS", "RESTAURACION_RECHAZADA", mensajeError);
        return false;
    }

    // Crear respaldo preventivo antes de sobreescribir
    std::string respaldoPrevio, errPrev;
    crearRespaldo(respaldoPrevio, errPrev);

    std::ifstream in(rutaArchivo, std::ios::binary);
    char magic[8];
    std::string fecha;
    uint32_t cantArchivos = 0;
    uint64_t tamPayload = 0, checksum = 0;

    in.read(magic, 8);
    leerString(in, fecha);
    in.read(reinterpret_cast<char*>(&cantArchivos), sizeof(cantArchivos));
    in.read(reinterpret_cast<char*>(&tamPayload), sizeof(tamPayload));
    in.read(reinterpret_cast<char*>(&checksum), sizeof(checksum));

    // Extraer primero a archivos .tmp
    ColeccionDinamica<std::string> nombresExtraidos;
    for (uint32_t i = 0; i < cantArchivos; ++i) {
        uint32_t lenNombre = 0;
        if (!in.read(reinterpret_cast<char*>(&lenNombre), sizeof(lenNombre)) || lenNombre == 0 || lenNombre > 255) {
            mensajeError = "Nombre de archivo interno invalido durante extraccion.";
            in.close();
            return false;
        }
        std::string nombre(lenNombre, '\0');
        in.read(&nombre[0], lenNombre);

        uint64_t lenContenido = 0;
        in.read(reinterpret_cast<char*>(&lenContenido), sizeof(lenContenido));
        std::string contenido(static_cast<size_t>(lenContenido), '\0');
        if (lenContenido > 0) {
            in.read(&contenido[0], static_cast<std::streamsize>(lenContenido));
        }

        std::string rutaTmp = rutaDatos() + "/" + nombre + ".restore.tmp";
        std::ofstream outTmp(rutaTmp, std::ios::binary | std::ios::trunc);
        if (!outTmp.is_open()) {
            mensajeError = "No se pudo escribir archivo temporal de restauracion: " + nombre;
            in.close();
            return false;
        }
        if (lenContenido > 0) {
            outTmp.write(contenido.data(), static_cast<std::streamsize>(lenContenido));
        }
        outTmp.close();
        nombresExtraidos.agregar(nombre);
    }
    in.close();

    // Reemplazar archivos activos de manera segura
    for (int i = 0; i < nombresExtraidos.tamano(); ++i) {
        std::string nombre = nombresExtraidos[i];
        reemplazarArchivoSeguro(rutaDatos() + "/" + nombre + ".restore.tmp",
                                rutaDatos() + "/" + nombre);
    }

    registrarBitacora("RESPALDOS", "RESTAURACION_EXITOSA", "Restaurado desde: " + info.nombreArchivo);
    return true;
}

bool Archivos::generarDatosInicialesPrueba(std::string& mensajeOut) {
    inicializarDirectorios();

    ColeccionDinamica<Editorial> eds;
    eds.agregar(Editorial("ED-001", "Editorial Alfaomega", "Lic. Carlos Mendoza", "2234-5510", "ventas@alfaomega.hn", true));
    eds.agregar(Editorial("ED-002", "McGraw-Hill Educacion", "Ing. Valeria Ruiz", "2239-8820", "contacto@mcgrawhill.com", true));

    ColeccionDinamica<Ejemplar> ejs;
    ejs.agregar(Ejemplar("EJ-101", "Estructuras de Datos en C++", "Luis Joyanes Aguilar", "Programacion", "978-8448156459", 850.00, 10, 10, 2, "ED-002", true));
    ejs.agregar(Ejemplar("EJ-102", "Algoritmos y Programacion", "Robert Sedgewick", "Computacion", "978-0321573513", 920.00, 5, 5, 2, "ED-001", true));
    ejs.agregar(Ejemplar("EJ-103", "Ingenieria de Software", "Ian Sommerville", "Sistemas", "978-6073206037", 780.00, 2, 1, 2, "ED-002", true));

    eds[0].asociarPublicacion("EJ-102");
    eds[1].asociarPublicacion("EJ-101");
    eds[1].asociarPublicacion("EJ-103");

    ColeccionDinamica<Lector> lecs;
    lecs.agregar(Lector("LEC-01", "0615-2007-00123", "Maria Fernanda Lopez", "9876-5432", "maria.lopez@unah.hn", true));
    lecs.agregar(Lector("LEC-02", "0801-2005-04512", "Jose Roberto Paz", "9911-2233", "jose.paz@unicah.edu", true));
    lecs.agregar(Lector("LEC-03", "0601-2004-00988", "Pedro Antonio Gomez (Bloqueado)", "8844-1100", "pedro.gomez@correo.hn", false));

    if (!guardarEditoriales(eds) || !guardarEjemplares(ejs) || !guardarLectores(lecs)) {
        mensajeOut = "Error al escribir los datos de prueba.";
        return false;
    }

    registrarBitacora("SISTEMA", "DATOS_PRUEBA", "Catalogos iniciales de prueba generados.");
    mensajeOut = "Se generaron 2 editoriales, 3 ejemplares y 3 lectores (incluyendo 1 bloqueado para pruebas).";
    return true;
}
