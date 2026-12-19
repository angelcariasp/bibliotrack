#ifndef VENTANALECTORES_H
#define VENTANALECTORES_H

#include <QWidget>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>
#include "modelos/Lectores.h"
#include "modelos/Prestamos.h"
#include "modulos/ColeccionDinamica.h"

class VentanaLectores : public QWidget {
    Q_OBJECT

public:
    explicit VentanaLectores(QWidget *parent = nullptr);
    ~VentanaLectores() override = default;

public slots:
    void recargarDatos();

private slots:
    void registrarLector();
    void modificarLector();
    void alternarEstadoLector();
    void limpiarFormulario();
    void filtrarTabla();
    void seleccionarLectorTabla(int row, int column);

private:
    ColeccionDinamica<Lector> lectores;
    ColeccionDinamica<Prestamo> prestamos;

    QLineEdit *txtBuscar;
    QLineEdit *txtCodigo;
    QLineEdit *txtIdentidad;
    QLineEdit *txtNombre;
    QLineEdit *txtTelefono;
    QLineEdit *txtCorreo;
    QCheckBox *chkActivo;

    QPushButton *btnRegistrar;
    QPushButton *btnModificar;
    QPushButton *btnAlternarEstado;
    QPushButton *btnLimpiar;

    QTableWidget *tablaLectores;
    QTableWidget *tablaHistorialLector;
    QLabel *lblResumenHistorial;

    void construirUI();
    void refrescarTablaLectores();
    void mostrarHistorialLector(const std::string& codigoLector);
    int buscarIndicePorCodigo(const std::string& codigo) const;
    bool tienePrestamosPendientes(const std::string& codigoLector) const;
};

#endif
