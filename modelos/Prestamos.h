#ifndef PRESTAMOS_H
#define PRESTAMOS_H

#include <string>
#include "modulos/ColeccionDinamica.h"

enum class EstadoPrestamo {
    ACTIVO = 0,
    PARCIAL = 1,
    DEVUELTO = 2,
    ANULADO = 3
};

struct DetallePrestamo {
    std::string codigoEjemplar;
    std::string tituloEjemplar;
    int cantidadPrestada;
    int cantidadDevuelta;
    double valorReposicionUnitario;

    DetallePrestamo()
        : cantidadPrestada(0), cantidadDevuelta(0), valorReposicionUnitario(0.0) {}

    int pendientesPorDevolver() const {
        int pend = cantidadPrestada - cantidadDevuelta;
        return pend > 0 ? pend : 0;
    }
};

class Prestamo {
private:
    std::string numeroComprobante;
    std::string codigoLector;
    std::string nombreLector;
    std::string fechaSalida;
    std::string fechaVencimiento;
    std::string fechaUltimaDevolucion;
    double tarifaDiariaMora;
    double moraAcumulada;
    bool moraPagada;
    EstadoPrestamo estado;
    std::string motivoAnulacion;

    ColeccionDinamica<DetallePrestamo> detalles;

public:
    Prestamo();

    std::string getNumeroComprobante() const;
    std::string getCodigoLector() const;
    std::string getNombreLector() const;
    std::string getFechaSalida() const;
    std::string getFechaVencimiento() const;
    std::string getFechaUltimaDevolucion() const;
    double getTarifaDiariaMora() const;
    double getMoraAcumulada() const;
    bool isMoraPagada() const;
    EstadoPrestamo getEstado() const;
    std::string getEstadoTexto() const;
    std::string getMotivoAnulacion() const;

    void setNumeroComprobante(const std::string& val);
    void setCodigoLector(const std::string& val);
    void setNombreLector(const std::string& val);
    void setFechaSalida(const std::string& val);
    void setFechaVencimiento(const std::string& val);
    void setFechaUltimaDevolucion(const std::string& val);
    void setTarifaDiariaMora(double val);
    void setMoraAcumulada(double val);
    void setMoraPagada(bool val);
    void setEstado(EstadoPrestamo val);
    void setMotivoAnulacion(const std::string& val);

    void agregarDetalle(const DetallePrestamo& det);
    const ColeccionDinamica<DetallePrestamo>& getDetalles() const;
    ColeccionDinamica<DetallePrestamo>& getDetallesMutable();

    int totalEjemplaresPrestados() const;
    int totalEjemplaresPendientes() const;
    double valorTotalReposicion() const;

    double calcularMoraPorDevolucion(int cantidadEjemplares, int diasAtraso) const;

    bool registrarDevolucionItem(const std::string& codigoEjemplar, int cantidadADevolver,
                                 int diasAtraso, const std::string& fechaDevolucion,
                                 double& moraGeneradaOut);

    bool registrarPagoMora();

    bool marcarAnulado(const std::string& motivo);
};

#endif
