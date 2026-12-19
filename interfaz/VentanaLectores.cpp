#include "VentanaLectores.h"
#include "modulos/Archivos.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>

VentanaLectores::VentanaLectores(QWidget *parent)
    : QWidget(parent, Qt::Window) {
    setWindowTitle("BiblioTrack - Gestion de Lectores e Historial de Prestamos");
    resize(1040, 680);
    construirUI();
    recargarDatos();
}

void VentanaLectores::construirUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(new QLabel("<h2>Gestion de Lectores, Estado e Historial</h2>", this));

    auto *grpForm = new QGroupBox("Datos del Lector", this);
    auto *grid = new QGridLayout(grpForm);

    txtCodigo = new QLineEdit(grpForm);
    txtCodigo->setPlaceholderText("Ej: LEC-04");
    txtIdentidad = new QLineEdit(grpForm);
    txtIdentidad->setPlaceholderText("Ej: 0801-2006-12345");
    txtNombre = new QLineEdit(grpForm);
    txtTelefono = new QLineEdit(grpForm);
    txtCorreo = new QLineEdit(grpForm);
    chkActivo = new QCheckBox("Lector Activo (habilitado para prestamos)", grpForm);
    chkActivo->setChecked(true);

    grid->addWidget(new QLabel("Codigo:", grpForm), 0, 0);
    grid->addWidget(txtCodigo, 0, 1);
    grid->addWidget(new QLabel("Identidad:", grpForm), 0, 2);
    grid->addWidget(txtIdentidad, 0, 3);

    grid->addWidget(new QLabel("Nombre Completo:", grpForm), 1, 0);
    grid->addWidget(txtNombre, 1, 1);
    grid->addWidget(new QLabel("Telefono:", grpForm), 1, 2);
    grid->addWidget(txtTelefono, 1, 3);

    grid->addWidget(new QLabel("Correo Electronico:", grpForm), 2, 0);
    grid->addWidget(txtCorreo, 2, 1);
    grid->addWidget(chkActivo, 2, 3);
    mainLayout->addWidget(grpForm);

    auto *btnBar = new QHBoxLayout();
    btnRegistrar = new QPushButton("Registrar Lector", this);
    btnModificar = new QPushButton("Modificar Seleccionado", this);
    btnAlternarEstado = new QPushButton("Activar / Bloquear Lector", this);
    btnLimpiar = new QPushButton("Limpiar Formulario", this);

    btnBar->addWidget(btnRegistrar);
    btnBar->addWidget(btnModificar);
    btnBar->addWidget(btnAlternarEstado);
    btnBar->addWidget(btnLimpiar);
    mainLayout->addLayout(btnBar);

    auto *searchBar = new QHBoxLayout();
    txtBuscar = new QLineEdit(this);
    txtBuscar->setPlaceholderText("Buscar lector por codigo, identidad o nombre...");
    searchBar->addWidget(new QLabel("Buscar:", this));
    searchBar->addWidget(txtBuscar, 1);
    mainLayout->addLayout(searchBar);

    tablaLectores = new QTableWidget(this);
    tablaLectores->setColumnCount(6);
    tablaLectores->setHorizontalHeaderLabels({
        "Codigo", "Identidad", "Nombre", "Telefono", "Correo", "Estado"
    });
    tablaLectores->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaLectores->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaLectores->setSelectionBehavior(QAbstractItemView::SelectRows);
    tablaLectores->setSelectionMode(QAbstractItemView::SingleSelection);
    mainLayout->addWidget(tablaLectores, 2);

    auto *grpHist = new QGroupBox("Historial de Prestamos y Multas del Lector Seleccionado", this);
    auto *layHist = new QVBoxLayout(grpHist);
    lblResumenHistorial = new QLabel("Seleccione un lector de la tabla superior para ver su historial.", grpHist);
    layHist->addWidget(lblResumenHistorial);

    tablaHistorialLector = new QTableWidget(grpHist);
    tablaHistorialLector->setColumnCount(6);
    tablaHistorialLector->setHorizontalHeaderLabels({
        "Comprobante", "Fecha Salida", "Vencimiento", "Estado", "Mora Acumulada", "Estado Mora"
    });
    tablaHistorialLector->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaHistorialLector->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layHist->addWidget(tablaHistorialLector);
    mainLayout->addWidget(grpHist, 1);

    connect(btnRegistrar, &QPushButton::clicked, this, &VentanaLectores::registrarLector);
    connect(btnModificar, &QPushButton::clicked, this, &VentanaLectores::modificarLector);
    connect(btnAlternarEstado, &QPushButton::clicked, this, &VentanaLectores::alternarEstadoLector);
    connect(btnLimpiar, &QPushButton::clicked, this, &VentanaLectores::limpiarFormulario);
    connect(txtBuscar, &QLineEdit::textChanged, this, &VentanaLectores::filtrarTabla);
    connect(tablaLectores, &QTableWidget::cellClicked, this, &VentanaLectores::seleccionarLectorTabla);
}

void VentanaLectores::recargarDatos() {
    std::string e1, e2;
    if (!Archivos::cargarLectores(lectores, e1)) {
        QMessageBox::critical(this, "Error de Archivo", QString::fromStdString(e1));
    }
    Archivos::cargarPrestamos(prestamos, e2);
    refrescarTablaLectores();
}

int VentanaLectores::buscarIndicePorCodigo(const std::string& codigo) const {
    for (int i = 0; i < lectores.tamano(); ++i) {
        if (lectores[i].getCodigo() == codigo) return i;
    }
    return -1;
}

bool VentanaLectores::tienePrestamosPendientes(const std::string& codigoLector) const {
    for (int i = 0; i < prestamos.tamano(); ++i) {
        if (prestamos[i].getCodigoLector() == codigoLector &&
            (prestamos[i].getEstado() == EstadoPrestamo::ACTIVO ||
             prestamos[i].getEstado() == EstadoPrestamo::PARCIAL)) {
            return true;
        }
    }
    return false;
}

void VentanaLectores::refrescarTablaLectores() {
    QString filtro = txtBuscar->text().trimmed().toLower();
    tablaLectores->setRowCount(0);

    for (int i = 0; i < lectores.tamano(); ++i) {
        const Lector& l = lectores[i];
        QString texto = QString::fromStdString(
            l.getCodigo() + " " + l.getIdentidad() + " " + l.getNombre()
        ).toLower();
        if (!filtro.isEmpty() && !texto.contains(filtro)) continue;

        int row = tablaLectores->rowCount();
        tablaLectores->insertRow(row);
        tablaLectores->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(l.getCodigo())));
        tablaLectores->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(l.getIdentidad())));
        tablaLectores->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(l.getNombre())));
        tablaLectores->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(l.getTelefono())));
        tablaLectores->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(l.getCorreo())));
        tablaLectores->setItem(row, 5, new QTableWidgetItem(l.isActivo() ? "Activo" : "Bloqueado / Inactivo"));
    }
}

void VentanaLectores::filtrarTabla() {
    refrescarTablaLectores();
}

void VentanaLectores::seleccionarLectorTabla(int row, int) {
    if (row < 0 || row >= tablaLectores->rowCount()) return;
    std::string cod = tablaLectores->item(row, 0)->text().toStdString();
    int idx = buscarIndicePorCodigo(cod);
    if (idx < 0) return;

    const Lector& l = lectores[idx];
    txtCodigo->setText(QString::fromStdString(l.getCodigo()));
    txtCodigo->setEnabled(false);
    txtIdentidad->setText(QString::fromStdString(l.getIdentidad()));
    txtNombre->setText(QString::fromStdString(l.getNombre()));
    txtTelefono->setText(QString::fromStdString(l.getTelefono()));
    txtCorreo->setText(QString::fromStdString(l.getCorreo()));
    chkActivo->setChecked(l.isActivo());

    mostrarHistorialLector(cod);
}

void VentanaLectores::mostrarHistorialLector(const std::string& codigoLector) {
    tablaHistorialLector->setRowCount(0);
    int totalPres = 0;
    double moraTotal = 0.0;
    double moraPendiente = 0.0;

    for (int i = 0; i < prestamos.tamano(); ++i) {
        const Prestamo& p = prestamos[i];
        if (p.getCodigoLector() != codigoLector) continue;

        ++totalPres;
        if (p.getEstado() != EstadoPrestamo::ANULADO) {
            moraTotal += p.getMoraAcumulada();
            if (!p.isMoraPagada()) {
                moraPendiente += p.getMoraAcumulada();
            }
        }

        int row = tablaHistorialLector->rowCount();
        tablaHistorialLector->insertRow(row);
        tablaHistorialLector->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(p.getNumeroComprobante())));
        tablaHistorialLector->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(p.getFechaSalida())));
        tablaHistorialLector->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(p.getFechaVencimiento())));
        tablaHistorialLector->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(p.getEstadoTexto())));
        tablaHistorialLector->setItem(row, 4, new QTableWidgetItem("L. " + QString::number(p.getMoraAcumulada(), 'f', 2)));
        QString estMora = (p.getMoraAcumulada() <= 0.0) ? "Sin Mora" : (p.isMoraPagada() ? "Pagada" : "Pendiente");
        tablaHistorialLector->setItem(row, 5, new QTableWidgetItem(estMora));
    }

    lblResumenHistorial->setText(
        "Lector: <b>" + QString::fromStdString(codigoLector) + "</b> | Prestamos historicos: <b>" +
        QString::number(totalPres) + "</b> | Mora total: <b>L. " +
        QString::number(moraTotal, 'f', 2) + "</b> | Mora pendiente: <b>L. " +
        QString::number(moraPendiente, 'f', 2) + "</b>"
    );
}

void VentanaLectores::limpiarFormulario() {
    txtCodigo->clear();
    txtCodigo->setEnabled(true);
    txtIdentidad->clear();
    txtNombre->clear();
    txtTelefono->clear();
    txtCorreo->clear();
    chkActivo->setChecked(true);
    tablaLectores->clearSelection();
    tablaHistorialLector->setRowCount(0);
    lblResumenHistorial->setText("Seleccione un lector de la tabla superior para ver su historial.");
}

void VentanaLectores::registrarLector() {
    std::string cod = txtCodigo->text().trimmed().toStdString();
    std::string id = txtIdentidad->text().trimmed().toStdString();
    std::string nom = txtNombre->text().trimmed().toStdString();
    std::string tel = txtTelefono->text().trimmed().toStdString();
    std::string cor = txtCorreo->text().trimmed().toStdString();

    if (cod.empty() || id.empty() || nom.empty()) {
        QMessageBox::warning(this, "Campos Obligatorios", "Codigo, Identidad y Nombre son obligatorios.");
        return;
    }

    if (buscarIndicePorCodigo(cod) >= 0) {
        QMessageBox::warning(this, "Codigo Duplicado", "Ya existe un lector con codigo: " + QString::fromStdString(cod));
        return;
    }

    for (int i = 0; i < lectores.tamano(); ++i) {
        if (lectores[i].getIdentidad() == id) {
            QMessageBox::warning(this, "Identidad Duplicada", "Ya existe un lector con esa identidad.");
            return;
        }
    }

    lectores.agregar(Lector(cod, id, nom, tel, cor, chkActivo->isChecked()));
    if (!Archivos::guardarLectores(lectores)) {
        lectores.eliminarEn(lectores.tamano() - 1);
        QMessageBox::critical(this, "Error", "No se pudo guardar en lectores.dat.");
        return;
    }

    Archivos::registrarBitacora("LECTORES", "REGISTRAR", cod + " - " + nom);
    refrescarTablaLectores();
    limpiarFormulario();
    QMessageBox::information(this, "Exito", "Lector registrado correctamente.");
}

void VentanaLectores::modificarLector() {
    std::string cod = txtCodigo->text().trimmed().toStdString();
    int idx = buscarIndicePorCodigo(cod);
    if (idx < 0) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un lector de la tabla para modificar.");
        return;
    }

    Lector* ptr = lectores.obtenerPtr(idx);
    ptr->setIdentidad(txtIdentidad->text().trimmed().toStdString());
    ptr->setNombre(txtNombre->text().trimmed().toStdString());
    ptr->setTelefono(txtTelefono->text().trimmed().toStdString());
    ptr->setCorreo(txtCorreo->text().trimmed().toStdString());
    ptr->setActivo(chkActivo->isChecked());

    if (!Archivos::guardarLectores(lectores)) {
        QMessageBox::critical(this, "Error", "No se pudo actualizar lectores.dat.");
        return;
    }

    Archivos::registrarBitacora("LECTORES", "MODIFICAR", cod + " - " + ptr->getNombre());
    refrescarTablaLectores();
    QMessageBox::information(this, "Actualizado", "Datos del lector actualizados.");
}

void VentanaLectores::alternarEstadoLector() {
    std::string cod = txtCodigo->text().trimmed().toStdString();
    int idx = buscarIndicePorCodigo(cod);
    if (idx < 0) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un lector de la tabla.");
        return;
    }

    Lector* ptr = lectores.obtenerPtr(idx);
    if (ptr->isActivo()) {
        if (tienePrestamosPendientes(cod)) {
            QMessageBox::warning(this, "Prestamos Pendientes",
                                 "No se puede bloquear/desactivar un lector con prestamos activos o parciales pendientes.");
            return;
        }
        auto resp = QMessageBox::question(this, "Confirmar Bloqueo",
                                          "Desea bloquear/desactivar al lector " + QString::fromStdString(cod) + "?");
        if (resp != QMessageBox::Yes) return;
        ptr->setActivo(false);
    } else {
        ptr->setActivo(true);
    }

    Archivos::guardarLectores(lectores);
    Archivos::registrarBitacora("LECTORES", ptr->isActivo() ? "ACTIVAR" : "BLOQUEAR", cod);
    chkActivo->setChecked(ptr->isActivo());
    refrescarTablaLectores();
}
