#include "VentanaDisponibilidad.h"
#include "modulos/Disponibilidad.h"
#include "modulos/Recursividad.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTabWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QColor>

VentanaDisponibilidad::VentanaDisponibilidad(QWidget *parent)
    : QWidget(parent, Qt::Window) {
    setWindowTitle("BiblioTrack - Disponibilidad, Movimientos y Algoritmos Recursivos");
    resize(1100, 700);
    construirUI();
    recargarDatos();
}

void VentanaDisponibilidad::construirUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(new QLabel("<h2>Control de Disponibilidad, Movimientos y Consultas Recursivas</h2>", this));

    auto *grpRec = new QGroupBox("Resultados en Vivo de Algoritmos Recursivos", this);
    auto *recLayout = new QVBoxLayout(grpRec);

    auto *kpiBar = new QHBoxLayout();
    lblValorReposicionRecursivo = new QLabel("Valor Reposicion (Sumatoria Rec.): L. 0.00", grpRec);
    lblCriticosRecursivo = new QLabel("En Minimo/Critico (Conteo Rec.): 0", grpRec);
    lblMasPrestadoRecursivo = new QLabel("Mas Solicitado (Maximo Rec.): N/A", grpRec);
    kpiBar->addWidget(lblValorReposicionRecursivo);
    kpiBar->addWidget(lblCriticosRecursivo);
    kpiBar->addWidget(lblMasPrestadoRecursivo);
    recLayout->addLayout(kpiBar);

    auto *binBar = new QHBoxLayout();
    txtCodigoBinario = new QLineEdit(grpRec);
    txtCodigoBinario->setPlaceholderText("Codigo exacto de ejemplar (ej: EJ-101)");
    btnBuscarBinario = new QPushButton("Busqueda Binaria Recursiva", grpRec);
    lblResultadoBinario = new QLabel("Ingrese un codigo para demostrar busqueda binaria recursiva.", grpRec);

    binBar->addWidget(new QLabel("Buscar por Codigo:", grpRec));
    binBar->addWidget(txtCodigoBinario);
    binBar->addWidget(btnBuscarBinario);
    binBar->addWidget(lblResultadoBinario, 1);
    recLayout->addLayout(binBar);

    mainLayout->addWidget(grpRec);

    auto *tabs = new QTabWidget(this);

    auto *tabDisp = new QWidget(tabs);
    auto *layDisp = new QVBoxLayout(tabDisp);

    auto *filterBar = new QHBoxLayout();
    cmbFiltroEstado = new QComboBox(tabDisp);
    cmbFiltroEstado->addItem("Todos los Ejemplares");
    cmbFiltroEstado->addItem("Disponibles (Stock > 0)");
    cmbFiltroEstado->addItem("Prestados Actualmente");
    cmbFiltroEstado->addItem("Agotados (Stock = 0)");
    cmbFiltroEstado->addItem("En Minimo Disponible / Critico");

    cmbOrdenMergeSort = new QComboBox(tabDisp);
    cmbOrdenMergeSort->addItem("Merge Sort: Codigo (A-Z)");
    cmbOrdenMergeSort->addItem("Merge Sort: Titulo (A-Z)");
    cmbOrdenMergeSort->addItem("Merge Sort: Valor Reposicion (Mayor a Menor)");
    cmbOrdenMergeSort->addItem("Merge Sort: Valor Reposicion (Menor a Mayor)");

    filterBar->addWidget(new QLabel("Filtrar Estado:", tabDisp));
    filterBar->addWidget(cmbFiltroEstado);
    filterBar->addWidget(new QLabel("Ordenamiento Recursivo:", tabDisp));
    filterBar->addWidget(cmbOrdenMergeSort);
    layDisp->addLayout(filterBar);

    tablaDisponibilidad = new QTableWidget(tabDisp);
    tablaDisponibilidad->setColumnCount(10);
    tablaDisponibilidad->setHorizontalHeaderLabels({
        "Codigo", "Titulo", "Categoria", "Total", "Disponible",
        "Prestados", "Minimo", "Valor Unit.", "Valor Inventario", "Estado Stock"
    });
    tablaDisponibilidad->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaDisponibilidad->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaDisponibilidad->setSelectionBehavior(QAbstractItemView::SelectRows);
    layDisp->addWidget(tablaDisponibilidad);

    tabs->addTab(tabDisp, "1. Disponibilidad y Alertas");

    auto *tabMov = new QWidget(tabs);
    auto *layMov = new QVBoxLayout(tabMov);

    auto *movBar = new QHBoxLayout();
    cmbTipoMovimiento = new QComboBox(tabMov);
    cmbTipoMovimiento->addItem("TODOS");
    cmbTipoMovimiento->addItem("ENTRADA_ADQUISICION");
    cmbTipoMovimiento->addItem("SALIDA_PRESTAMO");
    cmbTipoMovimiento->addItem("RETORNO_DEVOLUCION");
    cmbTipoMovimiento->addItem("REVERSION_ANULACION");

    txtBuscarMovimiento = new QLineEdit(tabMov);
    txtBuscarMovimiento->setPlaceholderText("Filtrar por codigo ejemplar, titulo o comprobante...");

    movBar->addWidget(new QLabel("Tipo Movimiento:", tabMov));
    movBar->addWidget(cmbTipoMovimiento);
    movBar->addWidget(new QLabel("Buscar:", tabMov));
    movBar->addWidget(txtBuscarMovimiento, 1);
    layMov->addLayout(movBar);

    tablaMovimientos = new QTableWidget(tabMov);
    tablaMovimientos->setColumnCount(6);
    tablaMovimientos->setHorizontalHeaderLabels({
        "Fecha y Hora", "Tipo Movimiento", "Codigo Ejemplar", "Titulo", "Cantidad", "Referencia"
    });
    tablaMovimientos->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaMovimientos->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layMov->addWidget(tablaMovimientos);

    tabs->addTab(tabMov, "2. Entradas, Salidas y Retornos (movimientos.dat)");
    mainLayout->addWidget(tabs);

    connect(cmbFiltroEstado, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VentanaDisponibilidad::actualizarVistaDisponibilidad);
    connect(cmbOrdenMergeSort, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VentanaDisponibilidad::actualizarVistaDisponibilidad);
    connect(btnBuscarBinario, &QPushButton::clicked,
            this, &VentanaDisponibilidad::ejecutarBusquedaBinariaRecursiva);
    connect(txtCodigoBinario, &QLineEdit::returnPressed,
            this, &VentanaDisponibilidad::ejecutarBusquedaBinariaRecursiva);
    connect(cmbTipoMovimiento, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VentanaDisponibilidad::filtrarMovimientos);
    connect(txtBuscarMovimiento, &QLineEdit::textChanged,
            this, &VentanaDisponibilidad::filtrarMovimientos);
}

void VentanaDisponibilidad::recargarDatos() {
    std::string e1, e2, e3;
    Archivos::cargarEjemplares(ejemplares, e1);
    Archivos::cargarPrestamos(prestamos, e2);
    Archivos::cargarMovimientos(movimientos, e3);

    actualizarIndicadoresRecursivos();
    actualizarVistaDisponibilidad();
    filtrarMovimientos();
}

void VentanaDisponibilidad::actualizarIndicadoresRecursivos() {
    double valorTotal = Recursividad::sumarValorReposicionCatalogo(ejemplares, true, true);
    int criticos = Recursividad::contarDisponibilidadCritica(ejemplares);

    EstadisticaTitulo top;
    bool hayTop = Recursividad::obtenerTituloMasPrestado(prestamos, top);

    lblValorReposicionRecursivo->setText(
        "<b>Valor Reposicion (Sumatoria Rec.):</b> L. " + QString::number(valorTotal, 'f', 2)
    );
    lblCriticosRecursivo->setText(
        "<b>En Minimo/Critico (Conteo Rec.):</b> " + QString::number(criticos) + " titulo(s)"
    );
    if (hayTop) {
        lblMasPrestadoRecursivo->setText(
            "<b>Mas Solicitado (Maximo Rec.):</b> " +
            QString::fromStdString(top.codigoEjemplar + " - " + top.tituloEjemplar) +
            " (" + QString::number(top.totalUnidadesPrestadas) + " unid.)"
        );
    } else {
        lblMasPrestadoRecursivo->setText("<b>Mas Solicitado (Maximo Rec.):</b> Sin prestamos registrados");
    }
}

void VentanaDisponibilidad::actualizarVistaDisponibilidad() {
    ColeccionDinamica<Ejemplar> ordenados = ejemplares;
    CriterioOrdenEjemplar crit = static_cast<CriterioOrdenEjemplar>(cmbOrdenMergeSort->currentIndex());
    Recursividad::mergeSortEjemplares(ordenados, crit);

    FiltroDisponibilidad filtro = static_cast<FiltroDisponibilidad>(cmbFiltroEstado->currentIndex());
    ColeccionDinamica<ResumenDisponibilidadItem> items =
        Disponibilidad::construirResumen(ordenados, prestamos, filtro);

    tablaDisponibilidad->setRowCount(items.tamano());
    for (int i = 0; i < items.tamano(); ++i) {
        const auto& it = items[i];
        tablaDisponibilidad->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(it.codigo)));
        tablaDisponibilidad->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(it.titulo)));
        tablaDisponibilidad->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(it.categoria)));
        tablaDisponibilidad->setItem(i, 3, new QTableWidgetItem(QString::number(it.cantidadTotal)));
        tablaDisponibilidad->setItem(i, 4, new QTableWidgetItem(QString::number(it.cantidadDisponible)));
        tablaDisponibilidad->setItem(i, 5, new QTableWidgetItem(QString::number(it.cantidadPrestada)));
        tablaDisponibilidad->setItem(i, 6, new QTableWidgetItem(QString::number(it.minimoDisponible)));
        tablaDisponibilidad->setItem(i, 7, new QTableWidgetItem("L. " + QString::number(it.valorReposicionUnitario, 'f', 2)));
        tablaDisponibilidad->setItem(i, 8, new QTableWidgetItem("L. " + QString::number(it.valorInventarioTotal, 'f', 2)));

        auto *itemEstado = new QTableWidgetItem(QString::fromStdString(it.estadoStock));
        if (it.estadoStock == "AGOTADO" || it.estadoStock == "CRITICO") {
            itemEstado->setForeground(QColor("#b71c1c"));
        }
        tablaDisponibilidad->setItem(i, 9, itemEstado);
    }
}

void VentanaDisponibilidad::ejecutarBusquedaBinariaRecursiva() {
    std::string codigo = txtCodigoBinario->text().trimmed().toStdString();
    if (codigo.empty()) {
        lblResultadoBinario->setText("Ingrese un codigo de ejemplar.");
        return;
    }

    Ejemplar encontrado;
    int llamadas = 0;
    int idx = Recursividad::busquedaBinariaPorCodigo(ejemplares, codigo, encontrado, llamadas);

    if (idx >= 0) {
        lblResultadoBinario->setStyleSheet("color: #1b5e20; font-weight: bold;");
        lblResultadoBinario->setText(
            "Encontrado en " + QString::number(llamadas) + " llamada(s) recursiva(s): " +
            QString::fromStdString(encontrado.getTitulo()) + " | Disponibles: " +
            QString::number(encontrado.getCantidadDisponible()) + "/" +
            QString::number(encontrado.getCantidadTotal())
        );
    } else {
        lblResultadoBinario->setStyleSheet("color: #b71c1c; font-weight: bold;");
        lblResultadoBinario->setText(
            "No encontrado tras " + QString::number(llamadas) + " llamada(s) recursiva(s)."
        );
    }
}

void VentanaDisponibilidad::filtrarMovimientos() {
    std::string tipo = cmbTipoMovimiento->currentText().toStdString();
    std::string q = txtBuscarMovimiento->text().trimmed().toStdString();
    ColeccionDinamica<MovimientoRecurso> filtrados =
        Disponibilidad::filtrarMovimientos(movimientos, tipo, q);

    tablaMovimientos->setRowCount(filtrados.tamano());
    for (int i = 0; i < filtrados.tamano(); ++i) {
        const auto& m = filtrados[i];
        tablaMovimientos->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(m.fechaHora)));
        tablaMovimientos->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(m.tipo)));
        tablaMovimientos->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(m.codigoEjemplar)));
        tablaMovimientos->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(m.tituloEjemplar)));
        tablaMovimientos->setItem(i, 4, new QTableWidgetItem(QString::number(m.cantidad)));
        tablaMovimientos->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(m.referencia)));
    }
}
