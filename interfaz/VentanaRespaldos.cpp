#include "VentanaRespaldos.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>

VentanaRespaldos::VentanaRespaldos(QWidget *parent)
    : QWidget(parent, Qt::Window), rolUsuario("Administrador") {
    setWindowTitle("BiblioTrack - Respaldos y Recuperacion de Datos");
    resize(920, 540);
    construirUI();
    refrescarTablaRespaldos();
}

void VentanaRespaldos::setRolUsuario(const std::string& rol) {
    rolUsuario = rol;
    bool esAdmin = (rolUsuario == "Administrador" || rolUsuario == "administrador");
    if (btnRestaurar != nullptr) {
        btnRestaurar->setEnabled(esAdmin);
        btnRestaurar->setToolTip(esAdmin
            ? "Restaurar copia seleccionada"
            : "Operacion restringida: solo un Administrador puede restaurar respaldos");
    }
}

void VentanaRespaldos::construirUI() {
    auto *mainLayout = new QVBoxLayout(this);

    auto *lblTitulo = new QLabel("<h2>Modulo de Respaldos y Restauracion Verificada</h2>", this);
    mainLayout->addWidget(lblTitulo);

    auto *lblDesc = new QLabel(
        "Genera copias empaquetadas con firma magica (BTRKBAK1) y checksum FNV-1a de 64 bits. "
        "Antes de restaurar, el sistema valida la integridad completa para evitar corrupcion de datos.",
        this
    );
    lblDesc->setWordWrap(true);
    mainLayout->addWidget(lblDesc);

    auto *btnBar = new QHBoxLayout();
    btnCrearRespaldo = new QPushButton("Crear Copia de Respaldo Ahora", this);
    btnValidar = new QPushButton("Validar Integridad Seleccionada", this);
    btnRestaurar = new QPushButton("Restaurar Respaldo Seleccionado", this);
    btnRefrescar = new QPushButton("Actualizar Lista", this);

    btnBar->addWidget(btnCrearRespaldo);
    btnBar->addWidget(btnValidar);
    btnBar->addWidget(btnRestaurar);
    btnBar->addWidget(btnRefrescar);
    mainLayout->addLayout(btnBar);

    tablaRespaldos = new QTableWidget(this);
    tablaRespaldos->setColumnCount(5);
    tablaRespaldos->setHorizontalHeaderLabels({
        "Archivo de Respaldo", "Fecha Creacion", "Archivos Incluidos", "Tamano (Bytes)", "Estado Integridad"
    });
    tablaRespaldos->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaRespaldos->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaRespaldos->setSelectionBehavior(QAbstractItemView::SelectRows);
    tablaRespaldos->setSelectionMode(QAbstractItemView::SingleSelection);
    mainLayout->addWidget(tablaRespaldos);

    lblEstadoIntegridad = new QLabel("Estado: Listo.", this);
    mainLayout->addWidget(lblEstadoIntegridad);

    connect(btnCrearRespaldo, &QPushButton::clicked, this, &VentanaRespaldos::crearRespaldoAhora);
    connect(btnValidar, &QPushButton::clicked, this, &VentanaRespaldos::validarRespaldoSeleccionado);
    connect(btnRestaurar, &QPushButton::clicked, this, &VentanaRespaldos::restaurarRespaldoSeleccionado);
    connect(btnRefrescar, &QPushButton::clicked, this, &VentanaRespaldos::refrescarTablaRespaldos);
}

void VentanaRespaldos::refrescarTablaRespaldos() {
    respaldos = Archivos::listarRespaldos();
    tablaRespaldos->setRowCount(respaldos.tamano());

    for (int i = 0; i < respaldos.tamano(); ++i) {
        const InfoRespaldo& inf = respaldos[i];
        tablaRespaldos->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(inf.nombreArchivo)));
        tablaRespaldos->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(inf.fechaCreacion)));
        tablaRespaldos->setItem(i, 2, new QTableWidgetItem(QString::number(inf.cantidadArchivos)));
        tablaRespaldos->setItem(i, 3, new QTableWidgetItem(QString::number(inf.tamanoBytes)));
        tablaRespaldos->setItem(i, 4, new QTableWidgetItem(inf.integro ? "VALIDO (OK)" : "CORRUPTO / INVALIDO"));
    }
}

void VentanaRespaldos::crearRespaldoAhora() {
    std::string rutaOut, errMsg;
    if (!Archivos::crearRespaldo(rutaOut, errMsg)) {
        QMessageBox::warning(this, "No se pudo respaldar", QString::fromStdString(errMsg));
        return;
    }
    refrescarTablaRespaldos();
    lblEstadoIntegridad->setText("Respaldo creado: " + QString::fromStdString(rutaOut));
    QMessageBox::information(this, "Respaldo Exitoso",
                             "Copia de seguridad creada y verificada en:\n" + QString::fromStdString(rutaOut));
}

void VentanaRespaldos::validarRespaldoSeleccionado() {
    int row = tablaRespaldos->currentRow();
    if (row < 0 || row >= respaldos.tamano()) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un archivo de respaldo de la tabla.");
        return;
    }

    InfoRespaldo info;
    bool ok = Archivos::validarRespaldo(respaldos[row].rutaCompleta, info);
    lblEstadoIntegridad->setText(QString::fromStdString(info.detalleValidacion));

    if (ok) {
        QMessageBox::information(this, "Validacion Exitosa", QString::fromStdString(info.detalleValidacion));
    } else {
        QMessageBox::critical(this, "Respaldo Danado", QString::fromStdString(info.detalleValidacion));
    }
    refrescarTablaRespaldos();
}

void VentanaRespaldos::restaurarRespaldoSeleccionado() {
    if (rolUsuario != "Administrador" && rolUsuario != "administrador") {
        QMessageBox::warning(this, "Permiso Denegado",
                             "Solo un usuario Administrador puede restaurar copias de seguridad.");
        return;
    }

    int row = tablaRespaldos->currentRow();
    if (row < 0 || row >= respaldos.tamano()) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un respaldo para restaurar.");
        return;
    }

    const InfoRespaldo& sel = respaldos[row];
    auto resp = QMessageBox::question(
        this, "Confirmar Restauracion Destructiva",
        "Esta accion reemplazara los archivos actuales del sistema con la copia:\n" +
        QString::fromStdString(sel.nombreArchivo) +
        "\n\nSe creara un respaldo preventivo automatico antes de sobrescribir. Desea continuar?"
    );
    if (resp != QMessageBox::Yes) return;

    std::string errMsg;
    if (!Archivos::restaurarRespaldo(sel.rutaCompleta, errMsg)) {
        QMessageBox::critical(this, "Restauracion Abortada", QString::fromStdString(errMsg));
        return;
    }

    refrescarTablaRespaldos();
    lblEstadoIntegridad->setText("Restauracion completada desde " + QString::fromStdString(sel.nombreArchivo));
    emit datosRestaurados();

    QMessageBox::information(this, "Restauracion Exitosa",
                             "Los datos han sido restaurados y sincronizados en las ventanas abiertas.");
}
