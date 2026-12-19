#include "VentanaEjemplares.h"
#include "modulos/Archivos.h"
#include "modelos/Prestamos.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>

VentanaEjemplares::VentanaEjemplares(QWidget *parent)
    : QWidget(parent, Qt::Window) {
    setWindowTitle("BiblioTrack - Catalogo y Mantenimiento de Ejemplares");
    resize(1060, 680);
    construirUI();
    recargarDatos();
}

void VentanaEjemplares::construirUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(new QLabel("<h2>Gestion del Catalogo de Ejemplares</h2>", this));

    auto *grpForm = new QGroupBox("Datos del Ejemplar", this);
    auto *grid = new QGridLayout(grpForm);

    txtCodigo = new QLineEdit(grpForm);
    txtCodigo->setPlaceholderText("Ej: EJ-104");
    txtTitulo = new QLineEdit(grpForm);
    txtAutor = new QLineEdit(grpForm);
    txtCategoria = new QLineEdit(grpForm);
    txtIsbn = new QLineEdit(grpForm);

    dblValorReposicion = new QDoubleSpinBox(grpForm);
    dblValorReposicion->setRange(1.0, 100000.0);
    dblValorReposicion->setPrefix("L. ");
    dblValorReposicion->setValue(500.0);

    spnCantidadTotal = new QSpinBox(grpForm);
    spnCantidadTotal->setRange(0, 10000);
    spnCantidadTotal->setValue(1);

    spnCantidadDisponible = new QSpinBox(grpForm);
    spnCantidadDisponible->setRange(0, 10000);
    spnCantidadDisponible->setValue(1);

    spnMinimoDisponible = new QSpinBox(grpForm);
    spnMinimoDisponible->setRange(0, 1000);
    spnMinimoDisponible->setValue(2);

    cmbEditorial = new QComboBox(grpForm);
    chkActivo = new QCheckBox("Ejemplar Activo", grpForm);
    chkActivo->setChecked(true);

    grid->addWidget(new QLabel("Codigo Unico:", grpForm), 0, 0);
    grid->addWidget(txtCodigo, 0, 1);
    grid->addWidget(new QLabel("Titulo:", grpForm), 0, 2);
    grid->addWidget(txtTitulo, 0, 3);

    grid->addWidget(new QLabel("Autor:", grpForm), 1, 0);
    grid->addWidget(txtAutor, 1, 1);
    grid->addWidget(new QLabel("Categoria:", grpForm), 1, 2);
    grid->addWidget(txtCategoria, 1, 3);

    grid->addWidget(new QLabel("ISBN:", grpForm), 2, 0);
    grid->addWidget(txtIsbn, 2, 1);
    grid->addWidget(new QLabel("Editorial:", grpForm), 2, 2);
    grid->addWidget(cmbEditorial, 2, 3);

    grid->addWidget(new QLabel("Valor Reposicion:", grpForm), 3, 0);
    grid->addWidget(dblValorReposicion, 3, 1);
    grid->addWidget(new QLabel("Cantidad Total:", grpForm), 3, 2);
    grid->addWidget(spnCantidadTotal, 3, 3);

    grid->addWidget(new QLabel("Cantidad Disponible:", grpForm), 4, 0);
    grid->addWidget(spnCantidadDisponible, 4, 1);
    grid->addWidget(new QLabel("Minimo Disponible:", grpForm), 4, 2);
    grid->addWidget(spnMinimoDisponible, 4, 3);

    grid->addWidget(chkActivo, 5, 1);
    mainLayout->addWidget(grpForm);

    auto *btnBar = new QHBoxLayout();
    btnRegistrar = new QPushButton("Registrar Ejemplar", this);
    btnModificar = new QPushButton("Modificar Seleccionado", this);
    btnAlternarEstado = new QPushButton("Activar / Desactivar", this);
    btnLimpiar = new QPushButton("Limpiar Formulario", this);

    btnBar->addWidget(btnRegistrar);
    btnBar->addWidget(btnModificar);
    btnBar->addWidget(btnAlternarEstado);
    btnBar->addWidget(btnLimpiar);
    mainLayout->addLayout(btnBar);

    auto *searchBar = new QHBoxLayout();
    txtBuscar = new QLineEdit(this);
    txtBuscar->setPlaceholderText("Buscar por codigo, titulo, autor, categoria o ISBN...");
    cmbFiltroEstado = new QComboBox(this);
    cmbFiltroEstado->addItem("Todos");
    cmbFiltroEstado->addItem("Solo Activos");
    cmbFiltroEstado->addItem("Solo Inactivos");
    cmbFiltroEstado->addItem("Disponibilidad Critica");

    searchBar->addWidget(new QLabel("Consulta:", this));
    searchBar->addWidget(txtBuscar, 1);
    searchBar->addWidget(new QLabel("Filtro:", this));
    searchBar->addWidget(cmbFiltroEstado);
    mainLayout->addLayout(searchBar);

    tablaEjemplares = new QTableWidget(this);
    tablaEjemplares->setColumnCount(10);
    tablaEjemplares->setHorizontalHeaderLabels({
        "Codigo", "Titulo", "Autor", "Categoria", "ISBN",
        "Valor Rep.", "Total", "Disponible", "Minimo", "Estado"
    });
    tablaEjemplares->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaEjemplares->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaEjemplares->setSelectionBehavior(QAbstractItemView::SelectRows);
    tablaEjemplares->setSelectionMode(QAbstractItemView::SingleSelection);
    mainLayout->addWidget(tablaEjemplares);

    connect(btnRegistrar, &QPushButton::clicked, this, &VentanaEjemplares::registrarEjemplar);
    connect(btnModificar, &QPushButton::clicked, this, &VentanaEjemplares::modificarEjemplar);
    connect(btnAlternarEstado, &QPushButton::clicked, this, &VentanaEjemplares::alternarEstadoEjemplar);
    connect(btnLimpiar, &QPushButton::clicked, this, &VentanaEjemplares::limpiarFormulario);
    connect(txtBuscar, &QLineEdit::textChanged, this, &VentanaEjemplares::filtrarTabla);
    connect(cmbFiltroEstado, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VentanaEjemplares::filtrarTabla);
    connect(tablaEjemplares, &QTableWidget::cellClicked, this, &VentanaEjemplares::seleccionarEjemplarTabla);
}

void VentanaEjemplares::recargarDatos() {
    std::string e1, e2;
    if (!Archivos::cargarEjemplares(ejemplares, e1)) {
        QMessageBox::critical(this, "Error de Archivo", QString::fromStdString(e1));
    }
    Archivos::cargarEditoriales(editoriales, e2);
    refrescarComboEditoriales();
    refrescarTabla();
}

void VentanaEjemplares::refrescarComboEditoriales() {
    cmbEditorial->clear();
    for (int i = 0; i < editoriales.tamano(); ++i) {
        if (!editoriales[i].isActivo()) continue;
        QString texto = QString::fromStdString(editoriales[i].getCodigo() + " - " + editoriales[i].getNombre());
        cmbEditorial->addItem(texto, QString::fromStdString(editoriales[i].getCodigo()));
    }
    if (cmbEditorial->count() == 0) {
        cmbEditorial->addItem("SIN-EDITORIAL", "");
    }
}

int VentanaEjemplares::buscarIndicePorCodigo(const std::string& codigo) const {
    for (int i = 0; i < ejemplares.tamano(); ++i) {
        if (ejemplares[i].getCodigo() == codigo) return i;
    }
    return -1;
}

bool VentanaEjemplares::tienePrestamosActivos(const std::string& codigoEjemplar) const {
    ColeccionDinamica<Prestamo> pres;
    std::string err;
    if (!Archivos::cargarPrestamos(pres, err)) return false;

    for (int i = 0; i < pres.tamano(); ++i) {
        const Prestamo& p = pres[i];
        if (p.getEstado() == EstadoPrestamo::ACTIVO || p.getEstado() == EstadoPrestamo::PARCIAL) {
            const auto& dets = p.getDetalles();
            for (int j = 0; j < dets.tamano(); ++j) {
                if (dets[j].codigoEjemplar == codigoEjemplar && dets[j].pendientesPorDevolver() > 0) {
                    return true;
                }
            }
        }
    }
    return false;
}

void VentanaEjemplares::refrescarTabla() {
    QString filtroTxt = txtBuscar->text().trimmed().toLower();
    int modoFiltro = cmbFiltroEstado->currentIndex();

    tablaEjemplares->setRowCount(0);
    for (int i = 0; i < ejemplares.tamano(); ++i) {
        const Ejemplar& ej = ejemplares[i];

        if (modoFiltro == 1 && !ej.isActivo()) continue;
        if (modoFiltro == 2 && ej.isActivo()) continue;
        if (modoFiltro == 3 && (!ej.isActivo() || ej.getCantidadDisponible() > ej.getMinimoDisponible())) continue;

        QString combinado = QString::fromStdString(
            ej.getCodigo() + " " + ej.getTitulo() + " " + ej.getAutor() + " " +
            ej.getCategoria() + " " + ej.getIsbn()
        ).toLower();
        if (!filtroTxt.isEmpty() && !combinado.contains(filtroTxt)) continue;

        int row = tablaEjemplares->rowCount();
        tablaEjemplares->insertRow(row);

        tablaEjemplares->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(ej.getCodigo())));
        tablaEjemplares->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(ej.getTitulo())));
        tablaEjemplares->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(ej.getAutor())));
        tablaEjemplares->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(ej.getCategoria())));
        tablaEjemplares->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(ej.getIsbn())));
        tablaEjemplares->setItem(row, 5, new QTableWidgetItem("L. " + QString::number(ej.getValorReposicion(), 'f', 2)));
        tablaEjemplares->setItem(row, 6, new QTableWidgetItem(QString::number(ej.getCantidadTotal())));
        tablaEjemplares->setItem(row, 7, new QTableWidgetItem(QString::number(ej.getCantidadDisponible())));
        tablaEjemplares->setItem(row, 8, new QTableWidgetItem(QString::number(ej.getMinimoDisponible())));
        tablaEjemplares->setItem(row, 9, new QTableWidgetItem(ej.isActivo() ? "Activo" : "Inactivo"));
    }
}

void VentanaEjemplares::filtrarTabla() {
    refrescarTabla();
}

void VentanaEjemplares::seleccionarEjemplarTabla(int row, int) {
    if (row < 0 || row >= tablaEjemplares->rowCount()) return;
    std::string cod = tablaEjemplares->item(row, 0)->text().toStdString();
    int idx = buscarIndicePorCodigo(cod);
    if (idx < 0) return;

    const Ejemplar& ej = ejemplares[idx];
    txtCodigo->setText(QString::fromStdString(ej.getCodigo()));
    txtCodigo->setEnabled(false);
    txtTitulo->setText(QString::fromStdString(ej.getTitulo()));
    txtAutor->setText(QString::fromStdString(ej.getAutor()));
    txtCategoria->setText(QString::fromStdString(ej.getCategoria()));
    txtIsbn->setText(QString::fromStdString(ej.getIsbn()));
    dblValorReposicion->setValue(ej.getValorReposicion());
    spnCantidadTotal->setValue(ej.getCantidadTotal());
    spnCantidadDisponible->setValue(ej.getCantidadDisponible());
    spnMinimoDisponible->setValue(ej.getMinimoDisponible());
    chkActivo->setChecked(ej.isActivo());

    int idxEd = cmbEditorial->findData(QString::fromStdString(ej.getCodigoEditorial()));
    if (idxEd >= 0) cmbEditorial->setCurrentIndex(idxEd);
}

void VentanaEjemplares::limpiarFormulario() {
    txtCodigo->clear();
    txtCodigo->setEnabled(true);
    txtTitulo->clear();
    txtAutor->clear();
    txtCategoria->clear();
    txtIsbn->clear();
    dblValorReposicion->setValue(500.0);
    spnCantidadTotal->setValue(1);
    spnCantidadDisponible->setValue(1);
    spnMinimoDisponible->setValue(2);
    chkActivo->setChecked(true);
    tablaEjemplares->clearSelection();
}

void VentanaEjemplares::registrarEjemplar() {
    std::string cod = txtCodigo->text().trimmed().toStdString();
    std::string tit = txtTitulo->text().trimmed().toStdString();
    std::string aut = txtAutor->text().trimmed().toStdString();
    std::string cat = txtCategoria->text().trimmed().toStdString();
    std::string isbn = txtIsbn->text().trimmed().toStdString();
    std::string codEd = cmbEditorial->currentData().toString().toStdString();

    if (cod.empty() || tit.empty() || aut.empty()) {
        QMessageBox::warning(this, "Campos Requeridos", "Codigo, Titulo y Autor son obligatorios.");
        return;
    }

    if (buscarIndicePorCodigo(cod) >= 0) {
        QMessageBox::warning(this, "Codigo Duplicado",
                             "Ya existe un ejemplar registrado con el codigo: " + QString::fromStdString(cod));
        return;
    }

    int total = spnCantidadTotal->value();
    int disp = spnCantidadDisponible->value();
    if (disp > total) {
        QMessageBox::warning(this, "Validacion de Stock",
                             "La cantidad disponible no puede ser mayor que la cantidad total.");
        return;
    }

    Ejemplar nuevo(cod, tit, aut, cat, isbn, dblValorReposicion->value(),
                   total, disp, spnMinimoDisponible->value(), codEd, chkActivo->isChecked());
    ejemplares.agregar(nuevo);

    if (!Archivos::guardarEjemplares(ejemplares)) {
        ejemplares.eliminarEn(ejemplares.tamano() - 1);
        QMessageBox::critical(this, "Error", "No se pudo guardar en ejemplares.dat.");
        return;
    }

    if (total > 0) {
        MovimientoRecurso mov;
        mov.fechaHora = Archivos::obtenerFechaHoraActual();
        mov.tipo = "ENTRADA_ADQUISICION";
        mov.codigoEjemplar = cod;
        mov.tituloEjemplar = tit;
        mov.cantidad = total;
        mov.referencia = "ALTA_CATALOGO";
        Archivos::registrarMovimiento(mov);
    }

    Archivos::registrarBitacora("EJEMPLARES", "REGISTRAR", cod + " - " + tit);
    refrescarTabla();
    limpiarFormulario();
    QMessageBox::information(this, "Ejemplar Registrado", "El ejemplar se guardo correctamente.");
}

void VentanaEjemplares::modificarEjemplar() {
    std::string cod = txtCodigo->text().trimmed().toStdString();
    int idx = buscarIndicePorCodigo(cod);
    if (idx < 0) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un ejemplar existente de la tabla para modificar.");
        return;
    }

    int total = spnCantidadTotal->value();
    int disp = spnCantidadDisponible->value();
    if (disp > total) {
        QMessageBox::warning(this, "Validacion", "La disponibilidad no puede superar la cantidad total.");
        return;
    }

    Ejemplar* ptr = ejemplares.obtenerPtr(idx);
    ptr->setTitulo(txtTitulo->text().trimmed().toStdString());
    ptr->setAutor(txtAutor->text().trimmed().toStdString());
    ptr->setCategoria(txtCategoria->text().trimmed().toStdString());
    ptr->setIsbn(txtIsbn->text().trimmed().toStdString());
    ptr->setValorReposicion(dblValorReposicion->value());
    ptr->setCantidadTotal(total);
    ptr->setCantidadDisponible(disp);
    ptr->setMinimoDisponible(spnMinimoDisponible->value());
    ptr->setCodigoEditorial(cmbEditorial->currentData().toString().toStdString());
    ptr->setActivo(chkActivo->isChecked());

    if (!Archivos::guardarEjemplares(ejemplares)) {
        QMessageBox::critical(this, "Error", "No se pudo actualizar ejemplares.dat.");
        return;
    }

    Archivos::registrarBitacora("EJEMPLARES", "MODIFICAR", cod + " - " + ptr->getTitulo());
    refrescarTabla();
    QMessageBox::information(this, "Modificado", "Cambios guardados en ejemplares.dat.");
}

void VentanaEjemplares::alternarEstadoEjemplar() {
    std::string cod = txtCodigo->text().trimmed().toStdString();
    int idx = buscarIndicePorCodigo(cod);
    if (idx < 0) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un ejemplar de la tabla.");
        return;
    }

    Ejemplar* ptr = ejemplares.obtenerPtr(idx);
    if (ptr->isActivo()) {
        if (tienePrestamosActivos(cod)) {
            QMessageBox::warning(this, "Registro Vinculado",
                                 "No se puede desactivar este ejemplar porque tiene unidades prestadas pendientes de devolucion.");
            return;
        }
        auto resp = QMessageBox::question(this, "Confirmar Desactivacion",
                                          "Desea desactivar el ejemplar " + QString::fromStdString(cod) +
                                          "? Se conservara su historial en el sistema.");
        if (resp != QMessageBox::Yes) return;
        ptr->setActivo(false);
    } else {
        ptr->setActivo(true);
    }

    Archivos::guardarEjemplares(ejemplares);
    Archivos::registrarBitacora("EJEMPLARES", ptr->isActivo() ? "ACTIVAR" : "DESACTIVAR", cod);
    chkActivo->setChecked(ptr->isActivo());
    refrescarTabla();
}
