#ifndef VENTANADISPONIBILIDAD_H
#define VENTANADISPONIBILIDAD_H

#include <QWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>
#include "modelos/Ejemplares.h"
#include "modelos/Prestamos.h"
#include "modulos/Archivos.h"
#include "modulos/ColeccionDinamica.h"

class VentanaDisponibilidad : public QWidget {
    Q_OBJECT

public:
    explicit VentanaDisponibilidad(QWidget *parent = nullptr);
    ~VentanaDisponibilidad() override = default;

public slots:
    void recargarDatos();

private slots:
    void actualizarVistaDisponibilidad();
    void ejecutarBusquedaBinariaRecursiva();
    void filtrarMovimientos();

private:
    ColeccionDinamica<Ejemplar> ejemplares;
    ColeccionDinamica<Prestamo> prestamos;
    ColeccionDinamica<MovimientoRecurso> movimientos;

    QComboBox *cmbFiltroEstado;
    QComboBox *cmbOrdenMergeSort;
    QLineEdit *txtCodigoBinario;
    QPushButton *btnBuscarBinario;
    QLabel *lblResultadoBinario;

    QLabel *lblValorReposicionRecursivo;
    QLabel *lblCriticosRecursivo;
    QLabel *lblMasPrestadoRecursivo;

    QTableWidget *tablaDisponibilidad;

    QComboBox *cmbTipoMovimiento;
    QLineEdit *txtBuscarMovimiento;
    QTableWidget *tablaMovimientos;

    void construirUI();
    void actualizarIndicadoresRecursivos();
};

#endif
