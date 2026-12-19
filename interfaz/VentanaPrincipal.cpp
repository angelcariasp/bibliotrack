#include "VentanaPrincipal.h"
#include "modulos/Archivos.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFrame>
#include <QMessageBox>
#include <QDate>

VentanaPrincipal::VentanaPrincipal(QWidget *parent)
    : QWidget(parent),
      usuarioActual("admin"),
      rolActual("Administrador"),
      sesionAutenticadaPorLogin(false) {
    construirUI();
    aplicarPermisosPorRol();
    actualizarIndicadores();
}

VentanaPrincipal::VentanaPrincipal(const QString& usuario, const QString& rol, QWidget *parent)
    : QWidget(parent),
      usuarioActual(usuario),
      rolActual(rol),
      sesionAutenticadaPorLogin(true) {
    construirUI();
    configurarSesion(usuario, rol, true);
    actualizarIndicadores();
}

void VentanaPrincipal::construirUI() {
    setWindowTitle("BiblioTrack - Sistema de Gestion Bibliotecaria y Prestamos");
    resize(920, 620);

    Archivos::inicializarDirectorios();

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);

    auto *headerFrame = new QFrame(this);
    headerFrame->setFrameShape(QFrame::StyledPanel);
    auto *headerLayout = new QHBoxLayout(headerFrame);

    auto *titleBox = new QVBoxLayout();
    auto *lblTitulo = new QLabel("<h2>BiblioTrack - Panel Principal</h2>", headerFrame);
    auto *lblSub = new QLabel("Control integral de catalogo, prestamos, disponibilidad, reportes y respaldos", headerFrame);
    titleBox->addWidget(lblTitulo);
    titleBox->addWidget(lblSub);
    headerLayout->addLayout(titleBox, 1);

    auto *sesionBox = new QVBoxLayout();
    lblUsuarioSesion = new QLabel(headerFrame);
    lblUsuarioSesion->setAlignment(Qt::AlignRight);

    auto *rolBar = new QHBoxLayout();
    cmbRolDemo = new QComboBox(headerFrame);
    cmbRolDemo->addItem("Administrador");
    cmbRolDemo->addItem("Operador");
    cmbRolDemo->setToolTip("Permite probar restricciones de rol antes de conectar VentanaLogin");

    btnCerrarSesion = new QPushButton("Cerrar Sesion", headerFrame);

    rolBar->addWidget(new QLabel("Rol activo:", headerFrame));
    rolBar->addWidget(cmbRolDemo);
    rolBar->addWidget(btnCerrarSesion);

    sesionBox->addWidget(lblUsuarioSesion);
    sesionBox->addLayout(rolBar);
    headerLayout->addLayout(sesionBox);

    mainLayout->addWidget(headerFrame);

    auto *grpIndicadores = new QGroupBox("Indicadores Operativos en Tiempo Real", this);
    auto *indMainLayout = new QVBoxLayout(grpIndicadores);
    auto *cardsLayout = new QGridLayout();

    auto crearTarjeta = [&](const QString& titulo, QLabel*& lblValor) -> QFrame* {
        auto *card = new QFrame(grpIndicadores);
        card->setFrameShape(QFrame::Box);
        auto *v = new QVBoxLayout(card);
        auto *t = new QLabel("<b>" + titulo + "</b>", card);
        lblValor = new QLabel("0", card);
        lblValor->setStyleSheet("font-size: 16px; font-weight: bold;");
        v->addWidget(t);
        v->addWidget(lblValor);
        return card;
    };

    cardsLayout->addWidget(crearTarjeta("Prestamos Activos / Vencidos", lblCardPrestamos), 0, 0);
    cardsLayout->addWidget(crearTarjeta("Titulos en Disponibilidad Critica", lblCardCriticos), 0, 1);
    cardsLayout->addWidget(crearTarjeta("Catalogo y Editoriales", lblCardCatalogo), 0, 2);
    cardsLayout->addWidget(crearTarjeta("Mora Pendiente de Cobro", lblCardMora), 0, 3);

    indMainLayout->addLayout(cardsLayout);

    auto *alertaBar = new QHBoxLayout();
    lblAlertaCriticaDetalle = new QLabel("Sin alertas de stock critico.", grpIndicadores);
    lblAlertaCriticaDetalle->setWordWrap(true);
    auto *btnRefrescarInd = new QPushButton("Actualizar Indicadores", grpIndicadores);
    alertaBar->addWidget(lblAlertaCriticaDetalle, 1);
    alertaBar->addWidget(btnRefrescarInd);
    indMainLayout->addLayout(alertaBar);

    mainLayout->addWidget(grpIndicadores);

    auto *modulosGrid = new QGridLayout();

    auto *grpCirculacion = new QGroupBox("Circulacion y Catalogo", this);
    auto *layCirc = new QVBoxLayout(grpCirculacion);

    btnPrestamos = new QPushButton("Prestamos, Devoluciones y Moras", grpCirculacion);
    btnEditoriales = new QPushButton("Editoriales y Adquisiciones", grpCirculacion);
    btnEjemplares = new QPushButton("Catalogo de Ejemplares", grpCirculacion);
    btnLectores = new QPushButton("Gestion de Lectores e Historial", grpCirculacion);

    btnPrestamos->setMinimumHeight(40);
    btnEditoriales->setMinimumHeight(40);
    btnEjemplares->setMinimumHeight(40);
    btnLectores->setMinimumHeight(40);

    layCirc->addWidget(btnPrestamos);
    layCirc->addWidget(btnEditoriales);
    layCirc->addWidget(btnEjemplares);
    layCirc->addWidget(btnLectores);

    auto *grpAdmin = new QGroupBox("Control, Reportes y Administracion", this);
    auto *layAdmin = new QVBoxLayout(grpAdmin);

    btnDisponibilidad = new QPushButton("Disponibilidad y Movimientos", grpAdmin);
    btnReportes = new QPushButton("Reportes y Exportacion TXT / CSV", grpAdmin);
    btnRespaldos = new QPushButton("Respaldos y Restauracion Verificada", grpAdmin);
    btnUsuarios = new QPushButton("Usuarios y Perfiles (Solo Admin)", grpAdmin);

    btnDisponibilidad->setMinimumHeight(40);
    btnReportes->setMinimumHeight(40);
    btnRespaldos->setMinimumHeight(40);
    btnUsuarios->setMinimumHeight(40);

    layAdmin->addWidget(btnDisponibilidad);
    layAdmin->addWidget(btnReportes);
    layAdmin->addWidget(btnRespaldos);
    layAdmin->addWidget(btnUsuarios);

    modulosGrid->addWidget(grpCirculacion, 0, 0);
    modulosGrid->addWidget(grpAdmin, 0, 1);
    mainLayout->addLayout(modulosGrid);

    auto *footerLayout = new QHBoxLayout();
    auto *lblPie = new QLabel("                                                                          ", this);

    auto *btnDemo = new QPushButton("Cargar Datos Iniciales de Prueba", this);

    footerLayout->addWidget(lblPie, 1);
    footerLayout->addWidget(btnDemo);
    mainLayout->addLayout(footerLayout);

    connect(btnEditoriales, &QPushButton::clicked, this, &VentanaPrincipal::abrirEditoriales);
    connect(btnPrestamos, &QPushButton::clicked, this, &VentanaPrincipal::abrirPrestamos);
    connect(btnRespaldos, &QPushButton::clicked, this, &VentanaPrincipal::abrirRespaldos);
    connect(btnEjemplares, &QPushButton::clicked, this, &VentanaPrincipal::abrirEjemplares);
    connect(btnLectores, &QPushButton::clicked, this, &VentanaPrincipal::abrirLectores);
    connect(btnDisponibilidad, &QPushButton::clicked, this, &VentanaPrincipal::abrirDisponibilidad);
    connect(btnReportes, &QPushButton::clicked, this, &VentanaPrincipal::abrirReportes);
    connect(btnUsuarios, &QPushButton::clicked, this, &VentanaPrincipal::abrirUsuarios);

    connect(btnRefrescarInd, &QPushButton::clicked, this, &VentanaPrincipal::actualizarIndicadores);
    connect(btnDemo, &QPushButton::clicked, this, &VentanaPrincipal::cargarDatosDemo);
    connect(btnCerrarSesion, &QPushButton::clicked, this, &VentanaPrincipal::cerrarSesion);
    connect(cmbRolDemo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VentanaPrincipal::cambiarRolSimulado);
}

void VentanaPrincipal::configurarSesion(const QString& usuario, const QString& rol, bool desdeLogin) {
    usuarioActual = usuario.trimmed().isEmpty() ? "usuario" : usuario.trimmed();
    rolActual = (rol.compare("Operador", Qt::CaseInsensitive) == 0) ? "Operador" : "Administrador";
    sesionAutenticadaPorLogin = desdeLogin;

    cmbRolDemo->blockSignals(true);
    cmbRolDemo->setCurrentText(rolActual);
    cmbRolDemo->setEnabled(!desdeLogin);
    cmbRolDemo->blockSignals(false);

    aplicarPermisosPorRol();
}

void VentanaPrincipal::cambiarRolSimulado(int) {
    if (sesionAutenticadaPorLogin) return;
    rolActual = cmbRolDemo->currentText();
    usuarioActual = (rolActual == "Administrador") ? "admin_demo" : "operador_demo";
    aplicarPermisosPorRol();

    if (ptrPrestamos) {
        ptrPrestamos->setRolUsuario(rolActual.toStdString());
    }
    if (ptrRespaldos) {
        ptrRespaldos->setRolUsuario(rolActual.toStdString());
    }
}

void VentanaPrincipal::aplicarPermisosPorRol() {
    bool esAdmin = (rolActual.compare("Administrador", Qt::CaseInsensitive) == 0);

    lblUsuarioSesion->setText(
        "Usuario: <b>" + usuarioActual + "</b> | Perfil: <b>" + rolActual + "</b>"
    );

    btnUsuarios->setEnabled(esAdmin);
    btnUsuarios->setToolTip(esAdmin
        ? "Administrar cuentas y roles del sistema"
        : "Acceso restringido: requiere rol Administrador");
}

void VentanaPrincipal::actualizarIndicadores() {
    ColeccionDinamica<Editorial> eds;
    ColeccionDinamica<Ejemplar> ejs;
    ColeccionDinamica<Prestamo> pres;
    std::string e1, e2, e3;

    Archivos::cargarEditoriales(eds, e1);
    Archivos::cargarEjemplares(ejs, e2);
    Archivos::cargarPrestamos(pres, e3);

    int activos = 0;
    int vencidos = 0;
    double moraPendiente = 0.0;
    QDate hoy = QDate::currentDate();

    for (int i = 0; i < pres.tamano(); ++i) {
        const Prestamo& p = pres[i];
        if (p.getEstado() == EstadoPrestamo::ACTIVO || p.getEstado() == EstadoPrestamo::PARCIAL) {
            ++activos;
            QDate fVen = QDate::fromString(QString::fromStdString(p.getFechaVencimiento()), "yyyy-MM-dd");
            if (fVen.isValid() && hoy > fVen) {
                ++vencidos;
            }
        }
        if (p.getEstado() != EstadoPrestamo::ANULADO && p.getMoraAcumulada() > 0.0 && !p.isMoraPagada()) {
            moraPendiente += p.getMoraAcumulada();
        }
    }

    int titulosActivos = 0;
    int unidadesDisponibles = 0;
    int criticos = 0;
    QStringList listaCriticos;

    for (int i = 0; i < ejs.tamano(); ++i) {
        const Ejemplar& ej = ejs[i];
        if (!ej.isActivo()) continue;
        ++titulosActivos;
        unidadesDisponibles += ej.getCantidadDisponible();

        if (ej.getCantidadDisponible() <= ej.getMinimoDisponible()) {
            ++criticos;
            listaCriticos << QString::fromStdString(ej.getCodigo()) +
                             " (" + QString::number(ej.getCantidadDisponible()) + "/" +
                             QString::number(ej.getMinimoDisponible()) + ")";
        }
    }

    lblCardPrestamos->setText(QString::number(activos) + " activos (" + QString::number(vencidos) + " vencidos)");
    lblCardCriticos->setText(QString::number(criticos) + " titulo(s)");
    lblCardCatalogo->setText(QString::number(titulosActivos) + " titulos (" + QString::number(unidadesDisponibles) + " disp.) | " +
                             QString::number(eds.tamano()) + " edit.");
    lblCardMora->setText("L. " + QString::number(moraPendiente, 'f', 2));

    if (criticos > 0) {
        lblCardCriticos->setStyleSheet("font-size: 16px; font-weight: bold; color: #b71c1c;");
        lblAlertaCriticaDetalle->setText("<b>Alerta de disponibilidad critica:</b> " + listaCriticos.join(", "));
        lblAlertaCriticaDetalle->setStyleSheet("color: #b71c1c;");
    } else {
        lblCardCriticos->setStyleSheet("font-size: 16px; font-weight: bold; color: #1b5e20;");
        lblAlertaCriticaDetalle->setText("Todos los titulos activos superan el minimo disponible.");
        lblAlertaCriticaDetalle->setStyleSheet("color: #1b5e20;");
    }
}

void VentanaPrincipal::recargarVentanasAbiertas() {
    actualizarIndicadores();
    if (ptrEditoriales) ptrEditoriales->recargarDatos();
    if (ptrPrestamos) ptrPrestamos->recargarDatos();
    if (ptrEjemplares) ptrEjemplares->recargarDatos();
    if (ptrLectores) ptrLectores->recargarDatos();
    if (ptrDisponibilidad) ptrDisponibilidad->recargarDatos();
    if (ptrReportes) ptrReportes->recargarDatos();
    if (ptrUsuarios) ptrUsuarios->recargarDatos();
}

void VentanaPrincipal::abrirEditoriales() {
    if (!ptrEditoriales) {
        ptrEditoriales = new VentanaEditoriales(this);
        ptrEditoriales->setAttribute(Qt::WA_DeleteOnClose);
        connect(ptrEditoriales, &QObject::destroyed, this, &VentanaPrincipal::actualizarIndicadores);
    }
    ptrEditoriales->show();
    ptrEditoriales->raise();
    ptrEditoriales->activateWindow();
}

void VentanaPrincipal::abrirPrestamos() {
    if (!ptrPrestamos) {
        ptrPrestamos = new VentanaPrestamos(this);
        ptrPrestamos->setAttribute(Qt::WA_DeleteOnClose);
        ptrPrestamos->setRolUsuario(rolActual.toStdString());
        connect(ptrPrestamos, &QObject::destroyed, this, &VentanaPrincipal::actualizarIndicadores);
    }
    ptrPrestamos->show();
    ptrPrestamos->raise();
    ptrPrestamos->activateWindow();
}

void VentanaPrincipal::abrirRespaldos() {
    if (!ptrRespaldos) {
        ptrRespaldos = new VentanaRespaldos(this);
        ptrRespaldos->setAttribute(Qt::WA_DeleteOnClose);
        ptrRespaldos->setRolUsuario(rolActual.toStdString());
        connect(ptrRespaldos, &VentanaRespaldos::datosRestaurados,
                this, &VentanaPrincipal::recargarVentanasAbiertas);
        connect(ptrRespaldos, &QObject::destroyed, this, &VentanaPrincipal::actualizarIndicadores);
    }
    ptrRespaldos->show();
    ptrRespaldos->raise();
    ptrRespaldos->activateWindow();
}

void VentanaPrincipal::abrirEjemplares() {
    if (!ptrEjemplares) {
        ptrEjemplares = new VentanaEjemplares(this);
        ptrEjemplares->setWindowFlag(Qt::Window);
        ptrEjemplares->setAttribute(Qt::WA_DeleteOnClose);
        connect(ptrEjemplares, &QObject::destroyed, this, &VentanaPrincipal::actualizarIndicadores);
    }
    ptrEjemplares->show();
    ptrEjemplares->raise();
    ptrEjemplares->activateWindow();
}

void VentanaPrincipal::abrirLectores() {
    if (!ptrLectores) {
        ptrLectores = new VentanaLectores(this);
        ptrLectores->setWindowFlag(Qt::Window);
        ptrLectores->setAttribute(Qt::WA_DeleteOnClose);
        connect(ptrLectores, &QObject::destroyed, this, &VentanaPrincipal::actualizarIndicadores);
    }
    ptrLectores->show();
    ptrLectores->raise();
    ptrLectores->activateWindow();
}

void VentanaPrincipal::abrirDisponibilidad() {
    if (!ptrDisponibilidad) {
        ptrDisponibilidad = new VentanaDisponibilidad(this);
        ptrDisponibilidad->setWindowFlag(Qt::Window);
        ptrDisponibilidad->setAttribute(Qt::WA_DeleteOnClose);
        connect(ptrDisponibilidad, &QObject::destroyed, this, &VentanaPrincipal::actualizarIndicadores);
    }
    ptrDisponibilidad->show();
    ptrDisponibilidad->raise();
    ptrDisponibilidad->activateWindow();
}

void VentanaPrincipal::abrirReportes() {
    if (!ptrReportes) {
        ptrReportes = new VentanaReportes(this);
        ptrReportes->setWindowFlag(Qt::Window);
        ptrReportes->setAttribute(Qt::WA_DeleteOnClose);
        connect(ptrReportes, &QObject::destroyed, this, &VentanaPrincipal::actualizarIndicadores);
    }
    ptrReportes->show();
    ptrReportes->raise();
    ptrReportes->activateWindow();
}

void VentanaPrincipal::abrirUsuarios() {
    if (rolActual.compare("Administrador", Qt::CaseInsensitive) != 0) {
        QMessageBox::warning(this, "Acceso Denegado",
                             "El perfil Operador no tiene permisos para administrar usuarios.");
        return;
    }
    if (!ptrUsuarios) {
        ptrUsuarios = new VentanaUsuarios(this);
        ptrUsuarios->setWindowFlag(Qt::Window);
        ptrUsuarios->setAttribute(Qt::WA_DeleteOnClose);
    }
    ptrUsuarios->show();
    ptrUsuarios->raise();
    ptrUsuarios->activateWindow();
}

void VentanaPrincipal::cerrarVentanasHijas() {
    if (ptrEditoriales) ptrEditoriales->close();
    if (ptrPrestamos) ptrPrestamos->close();
    if (ptrRespaldos) ptrRespaldos->close();
    if (ptrEjemplares) ptrEjemplares->close();
    if (ptrLectores) ptrLectores->close();
    if (ptrDisponibilidad) ptrDisponibilidad->close();
    if (ptrReportes) ptrReportes->close();
    if (ptrUsuarios) ptrUsuarios->close();
}

void VentanaPrincipal::cerrarSesion() {
    auto resp = QMessageBox::question(this, "Cerrar Sesion",
                                      "Desea cerrar la sesion actual de " + usuarioActual + "?");
    if (resp != QMessageBox::Yes) return;

    Archivos::registrarBitacora("SEGURIDAD", "CIERRE_SESION",
                                "Usuario: " + usuarioActual.toStdString() + " (" + rolActual.toStdString() + ")");
    cerrarVentanasHijas();
    emit sesionCerrada();

    if (sesionAutenticadaPorLogin) {
        close();
    } else {
        QMessageBox::information(this, "Sesion Cerrada",
                                 "Sesion registrada en bitacora.txt. Puede cambiar el rol arriba o cerrar la aplicacion.");
    }
}

void VentanaPrincipal::cargarDatosDemo() {
    std::string msg;
    if (Archivos::generarDatosInicialesPrueba(msg)) {
        recargarVentanasAbiertas();
        QMessageBox::information(this, "Datos Generados", QString::fromStdString(msg));
    } else {
        QMessageBox::warning(this, "Aviso", QString::fromStdString(msg));
    }
}
