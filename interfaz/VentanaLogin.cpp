#include "VentanaLogin.h"
#include "interfaz/VentanaPrincipal.h"
#include "modulos/Seguridad.h"
#include "modulos/Archivos.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QFrame>

VentanaLogin::VentanaLogin(QWidget *parent)
    : QWidget(parent) {
    setWindowTitle("BiblioTrack - Inicio de Sesion");
    resize(440, 340);
    Archivos::inicializarDirectorios();
    Seguridad::inicializarUsuariosPorDefecto();
    construirUI();
}

void VentanaLogin::construirUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);

    auto *lblHeader = new QLabel(
        "<h2 align='center'>BiblioTrack</h2>"
        "<p align='center'>Sistema de Gestion Bibliotecaria y Prestamos</p>",
        this
    );
    mainLayout->addWidget(lblHeader);

    auto *grpLogin = new QGroupBox("Control de Acceso", this);
    auto *form = new QFormLayout(grpLogin);

    txtUsuario = new QLineEdit(grpLogin);
    txtUsuario->setPlaceholderText("Ej: admin o operador");

    txtContrasena = new QLineEdit(grpLogin);
    txtContrasena->setEchoMode(QLineEdit::Password);
    txtContrasena->setPlaceholderText("Ingrese su contrasena");

    chkMostrarClave = new QCheckBox("Mostrar contrasena", grpLogin);

    form->addRow("Usuario:", txtUsuario);
    form->addRow("Contrasena:", txtContrasena);
    form->addRow("", chkMostrarClave);

    mainLayout->addWidget(grpLogin);

    lblMensajeError = new QLabel(this);
    lblMensajeError->setWordWrap(true);
    lblMensajeError->setStyleSheet("color: #b71c1c; font-weight: bold;");
    mainLayout->addWidget(lblMensajeError);

    btnIngresar = new QPushButton("Ingresar al Sistema", this);
    btnIngresar->setMinimumHeight(38);
    btnIngresar->setDefault(true);
    mainLayout->addWidget(btnIngresar);

    auto *lblAyuda = new QLabel(
        "<small>Usuarios iniciales: <b>admin / admin123</b> (Administrador) | "
        "<b>operador / oper123</b> (Operador)</small>",
        this
    );
    lblAyuda->setWordWrap(true);
    lblAyuda->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(lblAyuda);
    lblAyuda->hide();

    connect(btnIngresar, &QPushButton::clicked, this, &VentanaLogin::intentarIngreso);
    connect(txtContrasena, &QLineEdit::returnPressed, this, &VentanaLogin::intentarIngreso);
    connect(txtUsuario, &QLineEdit::returnPressed, this, &VentanaLogin::intentarIngreso);
    connect(chkMostrarClave, &QCheckBox::toggled, this, &VentanaLogin::alternarMostrarClave);
}

void VentanaLogin::alternarMostrarClave(bool checked) {
    txtContrasena->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
}

void VentanaLogin::intentarIngreso() {
    std::string user = txtUsuario->text().trimmed().toStdString();
    std::string pass = txtContrasena->text().toStdString();

    Usuario usuarioAuth;
    std::string msg;
    if (!Seguridad::autenticar(user, pass, usuarioAuth, msg)) {
        lblMensajeError->setText(QString::fromStdString(msg));
        txtContrasena->clear();
        txtContrasena->setFocus();
        return;
    }

    lblMensajeError->clear();
    txtContrasena->clear();

    auto *principal = new VentanaPrincipal(
        QString::fromStdString(usuarioAuth.getUsername()),
        QString::fromStdString(usuarioAuth.getRol())
    );
    principal->setAttribute(Qt::WA_DeleteOnClose);

    connect(principal, &VentanaPrincipal::sesionCerrada, this, [this]() {
        lblMensajeError->clear();
        txtContrasena->clear();
        this->show();
        this->raise();
        this->activateWindow();
    });

    principal->show();
    this->hide();
}
