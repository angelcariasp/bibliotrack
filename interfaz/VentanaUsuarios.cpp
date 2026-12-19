#include "VentanaUsuarios.h"
#include "modulos/Seguridad.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QLabel>

VentanaUsuarios::VentanaUsuarios(QWidget *parent)
    : QWidget(parent, Qt::Window) {
    setWindowTitle("BiblioTrack - Administracion de Usuarios y Perfiles");
    resize(900, 560);
    construirUI();
    recargarDatos();
}

void VentanaUsuarios::construirUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(new QLabel("<h2>Gestion de Usuarios, Roles y Seguridad</h2>", this));

    auto *grpForm = new QGroupBox("Datos de Cuenta", this);
    auto *form = new QFormLayout(grpForm);

    txtUsername = new QLineEdit(grpForm);
    txtUsername->setPlaceholderText("Identificador unico (ej: bibliotecario1)");
    txtNombre = new QLineEdit(grpForm);
    txtNombre->setPlaceholderText("Nombre completo del usuario");

    cmbRol = new QComboBox(grpForm);
    cmbRol->addItem("Operador");
    cmbRol->addItem("Administrador");

    txtPassword = new QLineEdit(grpForm);
    txtPassword->setEchoMode(QLineEdit::Password);
    txtPassword->setPlaceholderText("Contrasena inicial (minimo 4 caracteres)");

    chkActivo = new QCheckBox("Cuenta Activa", grpForm);
    chkActivo->setChecked(true);

    form->addRow("Usuario:", txtUsername);
    form->addRow("Nombre Completo:", txtNombre);
    form->addRow("Perfil / Rol:", cmbRol);
    form->addRow("Contrasena (al crear):", txtPassword);
    form->addRow("Estado:", chkActivo);
    mainLayout->addWidget(grpForm);

    auto *btnBar = new QHBoxLayout();
    btnRegistrar = new QPushButton("Registrar Usuario", this);
    btnActualizar = new QPushButton("Guardar Cambios", this);
    btnCambiarClave = new QPushButton("Restablecer Contrasena", this);
    btnDesbloquear = new QPushButton("Desbloquear Cuenta", this);
    btnLimpiar = new QPushButton("Limpiar", this);

    btnBar->addWidget(btnRegistrar);
    btnBar->addWidget(btnActualizar);
    btnBar->addWidget(btnCambiarClave);
    btnBar->addWidget(btnDesbloquear);
    btnBar->addWidget(btnLimpiar);
    mainLayout->addLayout(btnBar);

    tablaUsuarios = new QTableWidget(this);
    tablaUsuarios->setColumnCount(6);
    tablaUsuarios->setHorizontalHeaderLabels({
        "Usuario", "Nombre Completo", "Rol", "Estado", "Intentos Fallidos", "Hash Protegido (Prefijo)"
    });
    tablaUsuarios->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaUsuarios->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaUsuarios->setSelectionBehavior(QAbstractItemView::SelectRows);
    tablaUsuarios->setSelectionMode(QAbstractItemView::SingleSelection);
    mainLayout->addWidget(tablaUsuarios);

    connect(btnRegistrar, &QPushButton::clicked, this, &VentanaUsuarios::registrarUsuario);
    connect(btnActualizar, &QPushButton::clicked, this, &VentanaUsuarios::actualizarUsuario);
    connect(btnCambiarClave, &QPushButton::clicked, this, &VentanaUsuarios::cambiarClaveSeleccionado);
    connect(btnDesbloquear, &QPushButton::clicked, this, &VentanaUsuarios::desbloquearSeleccionado);
    connect(btnLimpiar, &QPushButton::clicked, this, &VentanaUsuarios::limpiarFormulario);
    connect(tablaUsuarios, &QTableWidget::cellClicked, this, &VentanaUsuarios::seleccionarUsuarioTabla);
}

void VentanaUsuarios::recargarDatos() {
    Seguridad::inicializarUsuariosPorDefecto();
    std::string err;
    if (!Seguridad::cargarUsuarios(usuarios, err)) {
        QMessageBox::critical(this, "Error de Seguridad", QString::fromStdString(err));
    }
    refrescarTabla();
}

void VentanaUsuarios::refrescarTabla() {
    tablaUsuarios->setRowCount(usuarios.tamano());
    for (int i = 0; i < usuarios.tamano(); ++i) {
        const Usuario& u = usuarios[i];
        QString estadoTxt = u.isActivo() ? "Activo" : "Inactivo";
        if (u.isBloqueadoTemporalmente()) {
            estadoTxt += " (Bloqueado " + QString::number(u.segundosRestantesBloqueo()) + "s)";
        }

        tablaUsuarios->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(u.getUsername())));
        tablaUsuarios->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(u.getNombreCompleto())));
        tablaUsuarios->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(u.getRol())));
        tablaUsuarios->setItem(i, 3, new QTableWidgetItem(estadoTxt));
        tablaUsuarios->setItem(i, 4, new QTableWidgetItem(QString::number(u.getIntentosFallidos())));
        tablaUsuarios->setItem(i, 5, new QTableWidgetItem(
            QString::fromStdString(u.getHashContrasena().substr(0, 12)) + "..."
        ));
    }
}

void VentanaUsuarios::seleccionarUsuarioTabla(int row, int) {
    if (row < 0 || row >= usuarios.tamano()) return;
    const Usuario& u = usuarios[row];
    txtUsername->setText(QString::fromStdString(u.getUsername()));
    txtUsername->setEnabled(false);
    txtNombre->setText(QString::fromStdString(u.getNombreCompleto()));
    cmbRol->setCurrentText(QString::fromStdString(u.getRol()));
    chkActivo->setChecked(u.isActivo());
    txtPassword->clear();
}

void VentanaUsuarios::limpiarFormulario() {
    txtUsername->clear();
    txtUsername->setEnabled(true);
    txtNombre->clear();
    cmbRol->setCurrentIndex(0);
    txtPassword->clear();
    chkActivo->setChecked(true);
    tablaUsuarios->clearSelection();
}

void VentanaUsuarios::registrarUsuario() {
    std::string msg;
    bool ok = Seguridad::registrarUsuario(
        txtUsername->text().trimmed().toStdString(),
        txtNombre->text().trimmed().toStdString(),
        cmbRol->currentText().toStdString(),
        txtPassword->text().toStdString(),
        msg
    );
    if (!ok) {
        QMessageBox::warning(this, "Validacion", QString::fromStdString(msg));
        return;
    }
    recargarDatos();
    limpiarFormulario();
    QMessageBox::information(this, "Exito", QString::fromStdString(msg));
}

void VentanaUsuarios::actualizarUsuario() {
    std::string user = txtUsername->text().trimmed().toStdString();
    if (user.empty()) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un usuario de la tabla para editar.");
        return;
    }
    std::string msg;
    bool ok = Seguridad::actualizarUsuario(
        user,
        txtNombre->text().trimmed().toStdString(),
        cmbRol->currentText().toStdString(),
        chkActivo->isChecked(),
        msg
    );
    if (!ok) {
        QMessageBox::warning(this, "No permitido", QString::fromStdString(msg));
        return;
    }
    recargarDatos();
    QMessageBox::information(this, "Actualizado", QString::fromStdString(msg));
}

void VentanaUsuarios::cambiarClaveSeleccionado() {
    std::string user = txtUsername->text().trimmed().toStdString();
    if (user.empty()) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un usuario de la tabla.");
        return;
    }
    bool okInput = false;
    QString nueva = QInputDialog::getText(
        this, "Restablecer Contrasena",
        "Nueva contrasena para " + QString::fromStdString(user) + ":",
        QLineEdit::Password, "", &okInput
    );
    if (!okInput) return;

    std::string msg;
    if (!Seguridad::cambiarContrasena(user, nueva.toStdString(), msg)) {
        QMessageBox::warning(this, "Error", QString::fromStdString(msg));
        return;
    }
    recargarDatos();
    QMessageBox::information(this, "Contrasena Actualizada", QString::fromStdString(msg));
}

void VentanaUsuarios::desbloquearSeleccionado() {
    std::string user = txtUsername->text().trimmed().toStdString();
    if (user.empty()) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un usuario de la tabla.");
        return;
    }
    std::string msg;
    if (!Seguridad::desbloquearUsuario(user, msg)) {
        QMessageBox::warning(this, "Error", QString::fromStdString(msg));
        return;
    }
    recargarDatos();
    QMessageBox::information(this, "Desbloqueado", QString::fromStdString(msg));
}
