#ifndef VENTANALOGIN_H
#define VENTANALOGIN_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QCheckBox>

class VentanaLogin : public QWidget {
    Q_OBJECT

public:
    explicit VentanaLogin(QWidget *parent = nullptr);
    ~VentanaLogin() override = default;

private slots:
    void intentarIngreso();
    void alternarMostrarClave(bool checked);

private:
    QLineEdit *txtUsuario;
    QLineEdit *txtContrasena;
    QCheckBox *chkMostrarClave;
    QPushButton *btnIngresar;
    QLabel *lblMensajeError;

    void construirUI();
};

#endif
