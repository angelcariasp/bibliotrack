#ifndef VENTANAREPORTES_H
#define VENTANAREPORTES_H

#include <QWidget>
#include <QComboBox>
#include <QDateEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>
#include "modulos/Reportes.h"

class VentanaReportes : public QWidget {
    Q_OBJECT

public:
    explicit VentanaReportes(QWidget *parent = nullptr);
    ~VentanaReportes() override = default;

public slots:
    void recargarDatos();

private slots:
    void generarVistaReporte();
    void exportarReporteTXT();
    void exportarReporteCSV();

private:
    DatosReporte reporteActual;

    QComboBox *cmbTipoReporte;
    QDateEdit *dateInicio;
    QDateEdit *dateFin;
    QPushButton *btnGenerar;
    QPushButton *btnExportarTXT;
    QPushButton *btnExportarCSV;
    QTableWidget *tablaReporte;
    QLabel *lblResumenReporte;

    void construirUI();
};

#endif
