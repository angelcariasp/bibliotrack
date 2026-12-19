#ifndef VENTANAEJEMPLARES_H
#define VENTANAEJEMPLARES_H

#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QTableWidget>
#include "modelos/Ejemplares.h"
#include "modelos/Editoriales.h"
#include "modulos/ColeccionDinamica.h"

class VentanaEjemplares : public QWidget {
    Q_OBJECT

public:
    explicit VentanaEjemplares(QWidget *parent = nullptr);
    ~VentanaEjemplares() override = default;

public slots:
    void recargarDatos();

private slots:
    void registrarEjemplar();
    void modificarEjemplar();
    void alternarEstadoEjemplar();
    void limpiarFormulario();
    void filtrarTabla();
    void seleccionarEjemplarTabla(int row, int column);

private:
    ColeccionDinamica<Ejemplar> ejemplares;
    ColeccionDinamica<Editorial> editoriales;

    QLineEdit *txtBuscar;
    QComboBox *cmbFiltroEstado;

    QLineEdit *txtCodigo;
    QLineEdit *txtTitulo;
    QLineEdit *txtAutor;
    QLineEdit *txtCategoria;
    QLineEdit *txtIsbn;
    QDoubleSpinBox *dblValorReposicion;
    QSpinBox *spnCantidadTotal;
    QSpinBox *spnCantidadDisponible;
    QSpinBox *spnMinimoDisponible;
    QComboBox *cmbEditorial;
    QCheckBox *chkActivo;

    QPushButton *btnRegistrar;
    QPushButton *btnModificar;
    QPushButton *btnAlternarEstado;
    QPushButton *btnLimpiar;
    QTableWidget *tablaEjemplares;

    void construirUI();
    void refrescarComboEditoriales();
    void refrescarTabla();
    int buscarIndicePorCodigo(const std::string& codigo) const;
    bool tienePrestamosActivos(const std::string& codigoEjemplar) const;
};

#endif
