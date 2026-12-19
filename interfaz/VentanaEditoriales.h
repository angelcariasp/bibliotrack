#ifndef VENTANAEDITORIALES_H
#define VENTANAEDITORIALES_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include "modulos/ColeccionDinamica.h"
#include "modelos/Editoriales.h"
#include "modelos/Ejemplares.h"

class VentanaEditoriales : public QWidget {
    Q_OBJECT

public:
    explicit VentanaEditoriales(QWidget *parent = nullptr);
    ~VentanaEditoriales() override = default;

public slots:
    void recargarDatos();

private slots:
    void registrarEditorial();
    void actualizarEditorial();
    void alternarEstadoEditorial();
    void limpiarFormulario();
    void seleccionarEditorialTabla(int row, int column);
    void asociarPublicacion();
    void registrarAdquisicion();

private:
    ColeccionDinamica<Editorial> editoriales;
    ColeccionDinamica<Ejemplar> ejemplares;

    QLineEdit *txtCodigo;
    QLineEdit *txtNombre;
    QLineEdit *txtContacto;
    QLineEdit *txtTelefono;
    QLineEdit *txtCorreo;
    QPushButton *btnRegistrar;
    QPushButton *btnActualizar;
    QPushButton *btnEstado;
    QPushButton *btnLimpiar;
    QTableWidget *tablaEditoriales;

    QComboBox *cmbEditorialOperacion;
    QComboBox *cmbEjemplarOperacion;
    QPushButton *btnAsociar;
    QSpinBox *spnCantidadAdquirida;
    QDoubleSpinBox *dblCostoUnitario;
    QLineEdit *txtObservacionesAdq;
    QPushButton *btnRegistrarAdquisicion;
    QTableWidget *tablaAdquisiciones;
    QLabel *lblPublicacionesAsociadas;

    void construirUI();
    void refrescarTablaEditoriales();
    void refrescarCombosYDetalle();
    int buscarIndiceEditorial(const std::string& codigo) const;
};

#endif
