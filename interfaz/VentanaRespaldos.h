#ifndef VENTANARESPALDOS_H
#define VENTANARESPALDOS_H

#include <QWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>
#include <string>
#include "modulos/ColeccionDinamica.h"
#include "modulos/Archivos.h"

class VentanaRespaldos : public QWidget {
    Q_OBJECT

public:
    explicit VentanaRespaldos(QWidget *parent = nullptr);
    ~VentanaRespaldos() override = default;

    void setRolUsuario(const std::string& rol);

signals:
    void datosRestaurados();

private slots:
    void crearRespaldoAhora();
    void validarRespaldoSeleccionado();
    void restaurarRespaldoSeleccionado();
    void refrescarTablaRespaldos();

private:
    std::string rolUsuario;
    ColeccionDinamica<InfoRespaldo> respaldos;

    QPushButton *btnCrearRespaldo;
    QPushButton *btnValidar;
    QPushButton *btnRestaurar;
    QPushButton *btnRefrescar;
    QTableWidget *tablaRespaldos;
    QLabel *lblEstadoIntegridad;

    void construirUI();
};

#endif