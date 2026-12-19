#include "Prestamos.h"

Prestamo::Prestamo()
    : tarifaDiariaMora(0.0), moraAcumulada(0.0), moraPagada(false), estado(EstadoPrestamo::ACTIVO) {}

std::string Prestamo::getNumeroComprobante() const { return numeroComprobante; }
std::string Prestamo::getCodigoLector() const { return codigoLector; }
std::string Prestamo::getNombreLector() const { return nombreLector; }
std::string Prestamo::getFechaSalida() const { return fechaSalida; }
std::string Prestamo::getFechaVencimiento() const { return fechaVencimiento; }
std::string Prestamo::getFechaUltimaDevolucion() const { return fechaUltimaDevolucion; }
double Prestamo::getTarifaDiariaMora() const { return tarifaDiariaMora; }
double Prestamo::getMoraAcumulada() const { return moraAcumulada; }
bool Prestamo::isMoraPagada() const { return moraPagada; }
EstadoPrestamo Prestamo::getEstado() const { return estado; }

std::string Prestamo::getEstadoTexto() const {
    switch (estado) {
        case EstadoPrestamo::ACTIVO:   return "ACTIVO";
        case EstadoPrestamo::PARCIAL:  return "DEVOLUCION PARCIAL";
        case EstadoPrestamo::DEVUELTO: return "DEVUELTO";
        case EstadoPrestamo::ANULADO:  return "ANULADO";
    }
    return "DESCONOCIDO";
}

std::string Prestamo::getMotivoAnulacion() const { return motivoAnulacion; }

void Prestamo::setNumeroComprobante(const std::string& val) { numeroComprobante = val; }
void Prestamo::setCodigoLector(const std::string& val) { codigoLector = val; }
void Prestamo::setNombreLector(const std::string& val) { nombreLector = val; }
void Prestamo::setFechaSalida(const std::string& val) { fechaSalida = val; }
void Prestamo::setFechaVencimiento(const std::string& val) { fechaVencimiento = val; }
void Prestamo::setFechaUltimaDevolucion(const std::string& val) { fechaUltimaDevolucion = val; }
void Prestamo::setTarifaDiariaMora(double val) { tarifaDiariaMora = val; }
void Prestamo::setMoraAcumulada(double val) { moraAcumulada = val; }
void Prestamo::setMoraPagada(bool val) { moraPagada = val; }
void Prestamo::setEstado(EstadoPrestamo val) { estado = val; }
void Prestamo::setMotivoAnulacion(const std::string& val) { motivoAnulacion = val; }

void Prestamo::agregarDetalle(const DetallePrestamo& det) {
    // Si el ejemplar ya esta en el detalle, acumular cantidad
    for (int i = 0; i < detalles.tamano(); ++i) {
        DetallePrestamo* ptr = detalles.obtenerPtr(i);
        if (ptr != nullptr && ptr->codigoEjemplar == det.codigoEjemplar) {
            ptr->cantidadPrestada += det.cantidadPrestada;
            return;
        }
    }
    detalles.agregar(det);
}

const ColeccionDinamica<DetallePrestamo>& Prestamo::getDetalles() const {
    return detalles;
}

ColeccionDinamica<DetallePrestamo>& Prestamo::getDetallesMutable() {
    return detalles;
}

int Prestamo::totalEjemplaresPrestados() const {
    int total = 0;
    for (int i = 0; i < detalles.tamano(); ++i) {
        total += detalles[i].cantidadPrestada;
    }
    return total;
}

int Prestamo::totalEjemplaresPendientes() const {
    int total = 0;
    for (int i = 0; i < detalles.tamano(); ++i) {
        total += detalles[i].pendientesPorDevolver();
    }
    return total;
}

double Prestamo::valorTotalReposicion() const {
    double total = 0.0;
    for (int i = 0; i < detalles.tamano(); ++i) {
        total += detalles[i].valorReposicionUnitario * detalles[i].cantidadPrestada;
    }
    return total;
}

double Prestamo::calcularMoraPorDevolucion(int cantidadEjemplares, int diasAtraso) const {
    if (cantidadEjemplares <= 0 || diasAtraso <= 0 || tarifaDiariaMora <= 0.0) {
        return 0.0;
    }
    return static_cast<double>(cantidadEjemplares) * static_cast<double>(diasAtraso) * tarifaDiariaMora;
}

bool Prestamo::registrarDevolucionItem(const std::string& codigoEjemplar, int cantidadADevolver,
                                       int diasAtraso, const std::string& fechaDevolucion,
                                       double& moraGeneradaOut) {
    moraGeneradaOut = 0.0;
    if (estado == EstadoPrestamo::DEVUELTO || estado == EstadoPrestamo::ANULADO) {
        return false; // Impide devoluciones duplicadas o sobre prestamos anulados
    }
    if (cantidadADevolver <= 0) return false;

    for (int i = 0; i < detalles.tamano(); ++i) {
        DetallePrestamo* item = detalles.obtenerPtr(i);
        if (item != nullptr && item->codigoEjemplar == codigoEjemplar) {
            if (cantidadADevolver > item->pendientesPorDevolver()) {
                return false; // Impide devolver mas de lo pendiente
            }
            item->cantidadDevuelta += cantidadADevolver;
            double mora = calcularMoraPorDevolucion(cantidadADevolver, diasAtraso);
            if (mora > 0.0) {
                moraAcumulada += mora;
                moraPagada = false; // Hay saldo nuevo pendiente
            }
            moraGeneradaOut = mora;
            fechaUltimaDevolucion = fechaDevolucion;

            if (totalEjemplaresPendientes() == 0) {
                estado = EstadoPrestamo::DEVUELTO;
            } else {
                estado = EstadoPrestamo::PARCIAL;
            }
            return true;
        }
    }
    return false;
}

bool Prestamo::registrarPagoMora() {
    if (estado == EstadoPrestamo::ANULADO) return false;
    if (moraAcumulada <= 0.0) return false;
    if (moraPagada) return false; // Impide cobros duplicados
    moraPagada = true;
    return true;
}

bool Prestamo::marcarAnulado(const std::string& motivo) {
    if (estado == EstadoPrestamo::ANULADO || estado == EstadoPrestamo::DEVUELTO) {
        return false;
    }
    estado = EstadoPrestamo::ANULADO;
    motivoAnulacion = motivo;
    return true;
}
