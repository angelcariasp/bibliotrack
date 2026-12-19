#ifndef VENTANAPRINCIPAL_H
#define VENTANAPRINCIPAL_H

#include <QWidget>
#include <QPointer>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QString>

#include "interfaz/VentanaEditoriales.h"
#include "interfaz/VentanaPrestamos.h"
#include "interfaz/VentanaRespaldos.h"
#include "interfaz/VentanaEjemplares.h"
#include "interfaz/VentanaLectores.h"
#include "interfaz/VentanaDisponibilidad.h"
#include "interfaz/VentanaReportes.h"
#include "interfaz/VentanaUsuarios.h"

class VentanaPrincipal : public QWidget {
    Q_OBJECT

public:
    explicit VentanaPrincipal(QWidget *parent = nullptr);
    VentanaPrincipal(const QString& usuario, const QString& rol, QWidget *parent = nullptr);
    ~VentanaPrincipal() override = default;

    void configurarSesion(const QString& usuario, const QString& rol, bool desdeLogin = true);

signals:
    void sesionCerrada();

public slots:
    void actualizarIndicadores();

private slots:

    void abrirEditoriales();
    void abrirPrestamos();
    void abrirRespaldos();

    void abrirEjemplares();
    void abrirLectores();
    void abrirUsuarios();

    void abrirDisponibilidad();
    void abrirReportes();

    void cambiarRolSimulado(int index);
    void cerrarSesion();
    void cargarDatosDemo();
    void recargarVentanasAbiertas();

private:
    QString usuarioActual;
    QString rolActual;
    bool sesionAutenticadaPorLogin;

    QPointer<VentanaEditoriales> ptrEditoriales;
    QPointer<VentanaPrestamos> ptrPrestamos;
    QPointer<VentanaRespaldos> ptrRespaldos;
    QPointer<VentanaEjemplares> ptrEjemplares;
    QPointer<VentanaLectores> ptrLectores;
    QPointer<VentanaDisponibilidad> ptrDisponibilidad;
    QPointer<VentanaReportes> ptrReportes;
    QPointer<VentanaUsuarios> ptrUsuarios;

    QLabel *lblUsuarioSesion;
    QComboBox *cmbRolDemo;
    QPushButton *btnCerrarSesion;

    QLabel *lblCardPrestamos;
    QLabel *lblCardCriticos;
    QLabel *lblCardCatalogo;
    QLabel *lblCardMora;
    QLabel *lblAlertaCriticaDetalle;

    QPushButton *btnEditoriales;
    QPushButton *btnPrestamos;
    QPushButton *btnRespaldos;
    QPushButton *btnEjemplares;
    QPushButton *btnLectores;
    QPushButton *btnUsuarios;
    QPushButton *btnDisponibilidad;
    QPushButton *btnReportes;

    void construirUI();
    void aplicarPermisosPorRol();
    void cerrarVentanasHijas();
};

#endif