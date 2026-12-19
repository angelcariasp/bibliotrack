#include "VentanaEditoriales.h"
#include "modulos/Archivos.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QTabWidget>

VentanaEditoriales::VentanaEditoriales(QWidget *parent)
    : QWidget(parent, Qt::Window) {
    setWindowTitle("BiblioTrack - Gestion de Editoriales y Adquisiciones");
    resize(980, 660);
    construirUI();
    recargarDatos();
}

void VentanaEditoriales::construirUI() {
    auto *mainLayout = new QVBoxLayout(this);

    auto *lblTitulo = new QLabel("<h2>Modulo de Editoriales, Publicaciones y Adquisiciones</h2>", this);
    mainLayout->addWidget(lblTitulo);

    auto *tabs = new QTabWidget(this);

    auto *tabCatalogo = new QWidget(tabs);
    auto *layoutCat = new QVBoxLayout(tabCatalogo);

    auto *grpForm = new QGroupBox("Datos de la Editorial", tabCatalogo);
    auto *formLayout = new QFormLayout(grpForm);

    txtCodigo = new QLineEdit(grpForm);
    txtCodigo->setPlaceholderText("Ej: ED-003");
    txtNombre = new QLineEdit(grpForm);
    txtNombre->setPlaceholderText("Nombre de la casa editorial");
    txtContacto = new QLineEdit(grpForm);
    txtContacto->setPlaceholderText("Nombre del representante o ejecutivo");
    txtTelefono = new QLineEdit(grpForm);
    txtTelefono->setPlaceholderText("Ej: 2234-5678");
    txtCorreo = new QLineEdit(grpForm);
    txtCorreo->setPlaceholderText("correo@editorial.com");

    formLayout->addRow("Codigo Unico (*):", txtCodigo);
    formLayout->addRow("Nombre (*):", txtNombre);
    formLayout->addRow("Persona de Contacto (*):", txtContacto);
    formLayout->addRow("Telefono:", txtTelefono);
    formLayout->addRow("Correo Electronico:", txtCorreo);

    auto *btnLayout = new QHBoxLayout();
    btnRegistrar = new QPushButton("Registrar Editorial", grpForm);
    btnActualizar = new QPushButton("Guardar Cambios", grpForm);
    btnEstado = new QPushButton("Activar / Desactivar", grpForm);
    btnLimpiar = new QPushButton("Limpiar", grpForm);

    btnLayout->addWidget(btnRegistrar);
    btnLayout->addWidget(btnActualizar);
    btnLayout->addWidget(btnEstado);
    btnLayout->addWidget(btnLimpiar);
    formLayout->addRow(btnLayout);

    layoutCat->addWidget(grpForm);

    tablaEditoriales = new QTableWidget(tabCatalogo);
    tablaEditoriales->setColumnCount(7);
    tablaEditoriales->setHorizontalHeaderLabels({
        "Codigo", "Nombre", "Contacto", "Telefono", "Correo", "Publicaciones", "Estado"
    });
    tablaEditoriales->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaEditoriales->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaEditoriales->setSelectionBehavior(QAbstractItemView::SelectRows);
    tablaEditoriales->setSelectionMode(QAbstractItemView::SingleSelection);
    layoutCat->addWidget(tablaEditoriales);

    tabs->addTab(tabCatalogo, "1. Catalogo de Editoriales");

    auto *tabAdq = new QWidget(tabs);
    auto *layoutAdq = new QVBoxLayout(tabAdq);

    auto *grpOp = new QGroupBox("Asociar Publicacion y Registrar Entrada de Ejemplares", tabAdq);
    auto *formOp = new QFormLayout(grpOp);

    cmbEditorialOperacion = new QComboBox(grpOp);
    cmbEjemplarOperacion = new QComboBox(grpOp);

    auto *asocRow = new QHBoxLayout();
    btnAsociar = new QPushButton("Asociar Publicacion a Editorial", grpOp);
    lblPublicacionesAsociadas = new QLabel("Publicaciones asociadas: Ninguna", grpOp);
    asocRow->addWidget(btnAsociar);
    asocRow->addWidget(lblPublicacionesAsociadas, 1);

    spnCantidadAdquirida = new QSpinBox(grpOp);
    spnCantidadAdquirida->setRange(1, 5000);
    spnCantidadAdquirida->setValue(5);

    dblCostoUnitario = new QDoubleSpinBox(grpOp);
    dblCostoUnitario->setRange(0.0, 100000.0);
    dblCostoUnitario->setPrefix("L. ");
    dblCostoUnitario->setDecimals(2);

    txtObservacionesAdq = new QLineEdit(grpOp);
    txtObservacionesAdq->setPlaceholderText("Ej: Factura #9821 - Lote semestre II");

    btnRegistrarAdquisicion = new QPushButton("Registrar Adquisicion (Incrementar Inventario)", grpOp);

    formOp->addRow("Editorial Activa:", cmbEditorialOperacion);
    formOp->addRow("Ejemplar del Catalogo:", cmbEjemplarOperacion);
    formOp->addRow("Vinculacion:", asocRow);
    formOp->addRow("Cantidad Adquirida:", spnCantidadAdquirida);
    formOp->addRow("Costo Unitario:", dblCostoUnitario);
    formOp->addRow("Observaciones / Factura:", txtObservacionesAdq);
    formOp->addRow(btnRegistrarAdquisicion);

    layoutAdq->addWidget(grpOp);

    tablaAdquisiciones = new QTableWidget(tabAdq);
    tablaAdquisiciones->setColumnCount(6);
    tablaAdquisiciones->setHorizontalHeaderLabels({
        "Fecha", "Editorial", "Cod. Ejemplar", "Titulo", "Cantidad", "Costo Unit."
    });
    tablaAdquisiciones->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaAdquisiciones->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layoutAdq->addWidget(tablaAdquisiciones);

    tabs->addTab(tabAdq, "2. Asociaciones y Adquisiciones");
    mainLayout->addWidget(tabs);

    connect(btnRegistrar, &QPushButton::clicked, this, &VentanaEditoriales::registrarEditorial);
    connect(btnActualizar, &QPushButton::clicked, this, &VentanaEditoriales::actualizarEditorial);
    connect(btnEstado, &QPushButton::clicked, this, &VentanaEditoriales::alternarEstadoEditorial);
    connect(btnLimpiar, &QPushButton::clicked, this, &VentanaEditoriales::limpiarFormulario);
    connect(tablaEditoriales, &QTableWidget::cellClicked, this, &VentanaEditoriales::seleccionarEditorialTabla);
    connect(btnAsociar, &QPushButton::clicked, this, &VentanaEditoriales::asociarPublicacion);
    connect(btnRegistrarAdquisicion, &QPushButton::clicked, this, &VentanaEditoriales::registrarAdquisicion);
    connect(cmbEditorialOperacion, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VentanaEditoriales::refrescarCombosYDetalle);
}

void VentanaEditoriales::recargarDatos() {
    std::string errEd, errEj;
    if (!Archivos::cargarEditoriales(editoriales, errEd)) {
        QMessageBox::warning(this, "Archivo Danado", QString::fromStdString(errEd));
    }
    if (!Archivos::cargarEjemplares(ejemplares, errEj)) {
        QMessageBox::warning(this, "Archivo Danado", QString::fromStdString(errEj));
    }
    refrescarTablaEditoriales();
    refrescarCombosYDetalle();
}

int VentanaEditoriales::buscarIndiceEditorial(const std::string& codigo) const {
    for (int i = 0; i < editoriales.tamano(); ++i) {
        if (editoriales[i].getCodigo() == codigo) return i;
    }
    return -1;
}

void VentanaEditoriales::refrescarTablaEditoriales() {
    tablaEditoriales->setRowCount(editoriales.tamano());
    for (int i = 0; i < editoriales.tamano(); ++i) {
        const Editorial& ed = editoriales[i];
        tablaEditoriales->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(ed.getCodigo())));
        tablaEditoriales->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(ed.getNombre())));
        tablaEditoriales->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(ed.getContacto())));
        tablaEditoriales->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(ed.getTelefono())));
        tablaEditoriales->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(ed.getCorreo())));
        tablaEditoriales->setItem(i, 5, new QTableWidgetItem(QString::number(ed.getPublicacionesAsociadas().tamano())));
        tablaEditoriales->setItem(i, 6, new QTableWidgetItem(ed.isActivo() ? "ACTIVA" : "INACTIVA"));
    }

    QString selActual = cmbEditorialOperacion->currentData().toString();
    cmbEditorialOperacion->blockSignals(true);
    cmbEditorialOperacion->clear();
    for (int i = 0; i < editoriales.tamano(); ++i) {
        if (editoriales[i].isActivo()) {
            QString cod = QString::fromStdString(editoriales[i].getCodigo());
            QString texto = cod + " - " + QString::fromStdString(editoriales[i].getNombre());
            cmbEditorialOperacion->addItem(texto, cod);
        }
    }
    int idxRestaurar = cmbEditorialOperacion->findData(selActual);
    if (idxRestaurar >= 0) cmbEditorialOperacion->setCurrentIndex(idxRestaurar);
    cmbEditorialOperacion->blockSignals(false);

    cmbEjemplarOperacion->clear();
    for (int i = 0; i < ejemplares.tamano(); ++i) {
        if (ejemplares[i].isActivo()) {
            QString cod = QString::fromStdString(ejemplares[i].getCodigo());
            QString texto = cod + " - " + QString::fromStdString(ejemplares[i].getTitulo()) +
                            " (Disp: " + QString::number(ejemplares[i].getCantidadDisponible()) + ")";
            cmbEjemplarOperacion->addItem(texto, cod);
        }
    }
}

void VentanaEditoriales::refrescarCombosYDetalle() {
    tablaAdquisiciones->setRowCount(0);
    QString codEd = cmbEditorialOperacion->currentData().toString();
    int idx = buscarIndiceEditorial(codEd.toStdString());
    if (idx < 0) {
        lblPublicacionesAsociadas->setText("Publicaciones asociadas: Ninguna");
        return;
    }

    const Editorial& ed = editoriales[idx];
    const auto& pubs = ed.getPublicacionesAsociadas();
    if (pubs.tamano() == 0) {
        lblPublicacionesAsociadas->setText("Publicaciones asociadas: Ninguna");
    } else {
        QStringList lista;
        for (int i = 0; i < pubs.tamano(); ++i) {
            lista << QString::fromStdString(pubs[i]);
        }
        lblPublicacionesAsociadas->setText("Publicaciones asociadas: " + lista.join(", "));
    }

    int fila = 0;
    for (int e = 0; e < editoriales.tamano(); ++e) {
        const auto& adqs = editoriales[e].getHistorialAdquisiciones();
        for (int a = 0; a < adqs.tamano(); ++a) {
            tablaAdquisiciones->insertRow(fila);
            tablaAdquisiciones->setItem(fila, 0, new QTableWidgetItem(QString::fromStdString(adqs[a].fecha)));
            tablaAdquisiciones->setItem(fila, 1, new QTableWidgetItem(QString::fromStdString(editoriales[e].getNombre())));
            tablaAdquisiciones->setItem(fila, 2, new QTableWidgetItem(QString::fromStdString(adqs[a].codigoEjemplar)));
            tablaAdquisiciones->setItem(fila, 3, new QTableWidgetItem(QString::fromStdString(adqs[a].tituloEjemplar)));
            tablaAdquisiciones->setItem(fila, 4, new QTableWidgetItem(QString::number(adqs[a].cantidadAdquirida)));
            tablaAdquisiciones->setItem(fila, 5, new QTableWidgetItem("L. " + QString::number(adqs[a].costoUnitario, 'f', 2)));
            ++fila;
        }
    }
}

void VentanaEditoriales::registrarEditorial() {
    std::string cod = txtCodigo->text().trimmed().toStdString();
    std::string nom = txtNombre->text().trimmed().toStdString();
    std::string con = txtContacto->text().trimmed().toStdString();
    std::string tel = txtTelefono->text().trimmed().toStdString();
    std::string cor = txtCorreo->text().trimmed().toStdString();

    if (cod.empty() || nom.empty() || con.empty()) {
        QMessageBox::warning(this, "Validacion", "Codigo, Nombre y Contacto son obligatorios.");
        return;
    }
    if (buscarIndiceEditorial(cod) >= 0) {
        QMessageBox::warning(this, "Codigo Duplicado", "Ya existe una editorial con el codigo: " + QString::fromStdString(cod));
        return;
    }

    editoriales.agregar(Editorial(cod, nom, con, tel, cor, true));
    if (!Archivos::guardarEditoriales(editoriales)) {
        QMessageBox::critical(this, "Error de Archivo", "No se pudo guardar editoriales.dat");
        return;
    }

    Archivos::registrarBitacora("EDITORIALES", "REGISTRO", "Editorial registrada: " + cod + " - " + nom);
    refrescarTablaEditoriales();
    refrescarCombosYDetalle();
    limpiarFormulario();
    QMessageBox::information(this, "Exito", "Editorial registrada correctamente.");
}

void VentanaEditoriales::actualizarEditorial() {
    std::string cod = txtCodigo->text().trimmed().toStdString();
    int idx = buscarIndiceEditorial(cod);
    if (idx < 0) {
        QMessageBox::warning(this, "No Encontrada", "Seleccione una editorial existente para actualizar.");
        return;
    }

    Editorial* ptr = editoriales.obtenerPtr(idx);
    if (ptr == nullptr) return;

    ptr->setNombre(txtNombre->text().trimmed().toStdString());
    ptr->setContacto(txtContacto->text().trimmed().toStdString());
    ptr->setTelefono(txtTelefono->text().trimmed().toStdString());
    ptr->setCorreo(txtCorreo->text().trimmed().toStdString());

    if (!Archivos::guardarEditoriales(editoriales)) {
        QMessageBox::critical(this, "Error", "No se pudieron guardar los cambios.");
        return;
    }

    Archivos::registrarBitacora("EDITORIALES", "MODIFICACION", "Editorial modificada: " + cod);
    refrescarTablaEditoriales();
    refrescarCombosYDetalle();
    QMessageBox::information(this, "Actualizado", "Datos de la editorial actualizados.");
}

void VentanaEditoriales::alternarEstadoEditorial() {
    std::string cod = txtCodigo->text().trimmed().toStdString();
    int idx = buscarIndiceEditorial(cod);
    if (idx < 0) {
        QMessageBox::warning(this, "Seleccion", "Seleccione una editorial de la tabla.");
        return;
    }

    Editorial* ptr = editoriales.obtenerPtr(idx);
    if (ptr == nullptr) return;

    auto resp = QMessageBox::question(this, "Confirmar Cambio de Estado",
                                      "Desea cambiar el estado activo/inactivo de la editorial " +
                                      QString::fromStdString(ptr->getNombre()) + "?");
    if (resp != QMessageBox::Yes) return;

    ptr->setActivo(!ptr->isActivo());
    Archivos::guardarEditoriales(editoriales);
    Archivos::registrarBitacora("EDITORIALES", "ESTADO",
                                cod + (ptr->isActivo() ? " ACTIVADA" : " DESACTIVADA"));
    refrescarTablaEditoriales();
    refrescarCombosYDetalle();
}

void VentanaEditoriales::limpiarFormulario() {
    txtCodigo->clear();
    txtCodigo->setReadOnly(false);
    txtNombre->clear();
    txtContacto->clear();
    txtTelefono->clear();
    txtCorreo->clear();
}

void VentanaEditoriales::seleccionarEditorialTabla(int row, int) {
    if (row < 0 || row >= editoriales.tamano()) return;
    const Editorial& ed = editoriales[row];
    txtCodigo->setText(QString::fromStdString(ed.getCodigo()));
    txtCodigo->setReadOnly(true);
    txtNombre->setText(QString::fromStdString(ed.getNombre()));
    txtContacto->setText(QString::fromStdString(ed.getContacto()));
    txtTelefono->setText(QString::fromStdString(ed.getTelefono()));
    txtCorreo->setText(QString::fromStdString(ed.getCorreo()));
}

void VentanaEditoriales::asociarPublicacion() {
    if (cmbEditorialOperacion->count() == 0 || cmbEjemplarOperacion->count() == 0) {
        QMessageBox::warning(this, "Datos Faltantes", "Debe haber al menos una editorial activa y un ejemplar.");
        return;
    }

    std::string codEd = cmbEditorialOperacion->currentData().toString().toStdString();
    std::string codEj = cmbEjemplarOperacion->currentData().toString().toStdString();

    int idx = buscarIndiceEditorial(codEd);
    if (idx < 0) return;

    Editorial* ptrEd = editoriales.obtenerPtr(idx);
    if (!ptrEd->asociarPublicacion(codEj)) {
        QMessageBox::information(this, "Ya Asociado", "Este ejemplar ya esta vinculado a la editorial seleccionada.");
        return;
    }

    Archivos::guardarEditoriales(editoriales);
    Archivos::registrarBitacora("EDITORIALES", "ASOCIACION", "Editorial " + codEd + " asociada con ejemplar " + codEj);
    refrescarTablaEditoriales();
    refrescarCombosYDetalle();
    QMessageBox::information(this, "Asociacion Exitosa", "Publicacion vinculada correctamente.");
}

void VentanaEditoriales::registrarAdquisicion() {
    if (cmbEditorialOperacion->count() == 0 || cmbEjemplarOperacion->count() == 0) {
        QMessageBox::warning(this, "Datos Faltantes", "Seleccione una editorial y un ejemplar validos.");
        return;
    }

    std::string codEd = cmbEditorialOperacion->currentData().toString().toStdString();
    std::string codEj = cmbEjemplarOperacion->currentData().toString().toStdString();
    int cantidad = spnCantidadAdquirida->value();
    double costo = dblCostoUnitario->value();
    std::string obs = txtObservacionesAdq->text().trimmed().toStdString();

    int idxEd = buscarIndiceEditorial(codEd);
    if (idxEd < 0) return;

    Ejemplar* ptrEj = nullptr;
    for (int i = 0; i < ejemplares.tamano(); ++i) {
        if (ejemplares[i].getCodigo() == codEj) {
            ptrEj = ejemplares.obtenerPtr(i);
            break;
        }
    }
    if (ptrEj == nullptr) {
        QMessageBox::critical(this, "Error", "No se encontro el ejemplar en el catalogo.");
        return;
    }

    ColeccionDinamica<Editorial> copiaEd = editoriales;
    ColeccionDinamica<Ejemplar> copiaEj = ejemplares;

    RegistroAdquisicion adq;
    adq.fecha = Archivos::obtenerFechaHoraActual();
    adq.codigoEjemplar = codEj;
    adq.tituloEjemplar = ptrEj->getTitulo();
    adq.cantidadAdquirida = cantidad;
    adq.costoUnitario = costo;
    adq.observaciones = obs;

    copiaEd[idxEd].agregarAdquisicion(adq);
    for (int i = 0; i < copiaEj.tamano(); ++i) {
        if (copiaEj[i].getCodigo() == codEj) {
            copiaEj[i].registrarAdquisicion(cantidad);
            break;
        }
    }

    MovimientoRecurso mov{adq.fecha, "ENTRADA_ADQUISICION", codEj, ptrEj->getTitulo(), cantidad, codEd};
    std::string errMsg;
    if (!Archivos::registrarAdquisicionAtomica(copiaEd, copiaEj, mov, errMsg, false)) {
        QMessageBox::critical(this, "Error en Transaccion", QString::fromStdString(errMsg));
        return;
    }

    editoriales = copiaEd;
    ejemplares = copiaEj;
    txtObservacionesAdq->clear();
    refrescarTablaEditoriales();
    refrescarCombosYDetalle();
    QMessageBox::information(this, "Adquisicion Registrada",
                             "Se agregaron " + QString::number(cantidad) +
                             " unidades al inventario disponible.");
}
