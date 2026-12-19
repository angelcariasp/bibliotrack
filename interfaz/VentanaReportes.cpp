#include "VentanaReportes.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QDate>

VentanaReportes::VentanaReportes(QWidget *parent)
    : QWidget(parent, Qt::Window) {
    setWindowTitle("BiblioTrack - Modulo de Reportes y Exportacion TXT / CSV");
    resize(1050, 660);
    construirUI();
    generarVistaReporte();
}

void VentanaReportes::construirUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(new QLabel("<h2>Generacion de Reportes Operativos y Exportacion</h2>", this));

    auto *grpFiltros = new QGroupBox("Parametros del Reporte", this);
    auto *bar = new QHBoxLayout(grpFiltros);

    cmbTipoReporte = new QComboBox(grpFiltros);
    cmbTipoReporte->addItem("1. Prestamos Diarios y por Periodo");
    cmbTipoReporte->addItem("2. Titulos Mas Prestados");
    cmbTipoReporte->addItem("3. Disponibilidad Critica y Agotados");
    cmbTipoReporte->addItem("4. Multas Cobradas y Pendientes");
    cmbTipoReporte->addItem("5. Historial de Lectores");
    cmbTipoReporte->addItem("6. Valor de Reposicion del Catalogo");
    cmbTipoReporte->addItem("7. Bitacora de Auditoria del Sistema");

    dateInicio = new QDateEdit(QDate::currentDate().addMonths(-1), grpFiltros);
    dateInicio->setCalendarPopup(true);
    dateInicio->setDisplayFormat("yyyy-MM-dd");

    dateFin = new QDateEdit(QDate::currentDate(), grpFiltros);
    dateFin->setCalendarPopup(true);
    dateFin->setDisplayFormat("yyyy-MM-dd");

    btnGenerar = new QPushButton("Consultar Reporte", grpFiltros);
    btnExportarTXT = new QPushButton("Exportar TXT", grpFiltros);
    btnExportarCSV = new QPushButton("Exportar CSV", grpFiltros);

    bar->addWidget(new QLabel("Reporte:", grpFiltros));
    bar->addWidget(cmbTipoReporte, 2);
    bar->addWidget(new QLabel("Desde:", grpFiltros));
    bar->addWidget(dateInicio);
    bar->addWidget(new QLabel("Hasta:", grpFiltros));
    bar->addWidget(dateFin);
    bar->addWidget(btnGenerar);
    bar->addWidget(btnExportarTXT);
    bar->addWidget(btnExportarCSV);

    mainLayout->addWidget(grpFiltros);

    tablaReporte = new QTableWidget(this);
    tablaReporte->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaReporte->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaReporte->setSelectionBehavior(QAbstractItemView::SelectRows);
    mainLayout->addWidget(tablaReporte);

    lblResumenReporte = new QLabel("Listo.", this);
    lblResumenReporte->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(lblResumenReporte);

    connect(btnGenerar, &QPushButton::clicked, this, &VentanaReportes::generarVistaReporte);
    connect(cmbTipoReporte, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VentanaReportes::generarVistaReporte);
    connect(btnExportarTXT, &QPushButton::clicked, this, &VentanaReportes::exportarReporteTXT);
    connect(btnExportarCSV, &QPushButton::clicked, this, &VentanaReportes::exportarReporteCSV);
}

void VentanaReportes::recargarDatos() {
    generarVistaReporte();
}

void VentanaReportes::generarVistaReporte() {
    TipoReporte tipo = static_cast<TipoReporte>(cmbTipoReporte->currentIndex());
    std::string fIni = dateInicio->date().toString("yyyy-MM-dd").toStdString();
    std::string fFin = dateFin->date().toString("yyyy-MM-dd").toStdString();

    reporteActual = Reportes::generarReporte(tipo, fIni, fFin);

    int cols = reporteActual.encabezados.tamano();
    tablaReporte->clear();
    tablaReporte->setColumnCount(cols);

    QStringList headers;
    for (int c = 0; c < cols; ++c) {
        headers << QString::fromStdString(reporteActual.encabezados[c]);
    }
    tablaReporte->setHorizontalHeaderLabels(headers);

    int rows = reporteActual.filas.tamano();
    tablaReporte->setRowCount(rows);
    for (int r = 0; r < rows; ++r) {
        const auto& celdas = reporteActual.filas[r].celdas;
        for (int c = 0; c < celdas.tamano() && c < cols; ++c) {
            tablaReporte->setItem(r, c, new QTableWidgetItem(QString::fromStdString(celdas[c])));
        }
    }

    lblResumenReporte->setText(QString::fromStdString(reporteActual.resumenFinal));
}

void VentanaReportes::exportarReporteTXT() {
    std::string ruta, err;
    if (!Reportes::exportarTXT(reporteActual, ruta, err)) {
        QMessageBox::warning(this, "Error de Exportacion", QString::fromStdString(err));
        return;
    }
    QMessageBox::information(this, "Reporte Exportado (TXT)",
                             "Archivo generado correctamente en:\n" + QString::fromStdString(ruta));
}

void VentanaReportes::exportarReporteCSV() {
    std::string ruta, err;
    if (!Reportes::exportarCSV(reporteActual, ruta, err)) {
        QMessageBox::warning(this, "Error de Exportacion", QString::fromStdString(err));
        return;
    }
    QMessageBox::information(this, "Reporte Exportado (CSV)",
                             "Archivo generado correctamente en:\n" + QString::fromStdString(ruta));
}
