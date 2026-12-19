#ifndef VENTANAPRESTAMOS_H
#define VENTANAPRESTAMOS_H

#include <QWidget>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>
#include <QCheckBox>
#include <string>
#include "modulos/ColeccionDinamica.h"
#include "modelos/Prestamos.h"
#include "modelos/Ejemplares.h"
#include "modelos/Lectores.h"

class VentanaPrestamos : public QWidget {
    Q_OBJECT

public:
    explicit VentanaPrestamos(QWidget *parent = nullptr);
    ~VentanaPrestamos() override = default;

    void setRolUsuario(const std::string& rol);

public slots:
    void recargarDatos();

private slots:
    void agregarItemCarrito();
    void quitarItemCarrito();
    void confirmarPrestamo();
    void seleccionarPrestamoTabla(int row, int column);
    void devolverEjemplarSeleccionado();
    void pagarMoraSeleccionada();
    void anularPrestamoSeleccionado();
    void verComprobanteSeleccionado();

private:
    std::string rolUsuario;
    ColeccionDinamica<Prestamo> prestamos;
    ColeccionDinamica<Ejemplar> ejemplares;
    ColeccionDinamica<Lector> lectores;
    ColeccionDinamica<DetallePrestamo> carritoActual;

    QComboBox *cmbLector;
    QDateEdit *dateSalida;
    QDateEdit *dateVencimiento;
    QDoubleSpinBox *dblTarifaMora;
    QComboBox *cmbEjemplar;
    QSpinBox *spnCantidadPrestamo;
    QPushButton *btnAgregarItem;
    QPushButton *btnQuitarItem;
    QTableWidget *tablaCarrito;
    QLabel *lblResumenCarrito;
    QCheckBox *chkSimularFallo;
    QPushButton *btnConfirmarPrestamo;

    QTableWidget *tablaPrestamos;
    QTableWidget *tablaDetallesPrestamo;
    QDateEdit *dateDevolucionReal;
    QSpinBox *spnCantidadDevolver;
    QPushButton *btnDevolverItem;
    QPushButton *btnPagarMora;
    QPushButton *btnAnularPrestamo;
    QPushButton *btnVerComprobante;
    QLabel *lblInfoSeleccion;

    void construirUI();
    void refrescarCombos();
    void refrescarTablaCarrito();
    void refrescarTablaPrestamos();
    void refrescarDetallesPrestamo(int idxPrestamo);
    int obtenerIndicePrestamoSeleccionado() const;
};

#endif
