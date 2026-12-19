#ifndef VENTANAUSUARIOS_H
#define VENTANAUSUARIOS_H

#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QTableWidget>
#include "modelos/Usuario.h"
#include "modulos/ColeccionDinamica.h"

class VentanaUsuarios : public QWidget {
    Q_OBJECT

public:
    explicit VentanaUsuarios(QWidget *parent = nullptr);
    ~VentanaUsuarios() override = default;

public slots:
    void recargarDatos();

private slots:
    void registrarUsuario();
    void actualizarUsuario();
    void cambiarClaveSeleccionado();
    void desbloquearSeleccionado();
    void limpiarFormulario();
    void seleccionarUsuarioTabla(int row, int column);

private:
    ColeccionDinamica<Usuario> usuarios;

    QLineEdit *txtUsername;
    QLineEdit *txtNombre;
    QComboBox *cmbRol;
    QLineEdit *txtPassword;
    QCheckBox *chkActivo;

    QPushButton *btnRegistrar;
    QPushButton *btnActualizar;
    QPushButton *btnCambiarClave;
    QPushButton *btnDesbloquear;
    QPushButton *btnLimpiar;
    QTableWidget *tablaUsuarios;

    void construirUI();
    void refrescarTabla();
};

#endif
