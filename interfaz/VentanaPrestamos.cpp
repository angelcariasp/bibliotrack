#include "VentanaPrestamos.h"
#include "modulos/Archivos.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QTabWidget>
#include <QDate>
#include <QFile>
#include <QTextStream>

VentanaPrestamos::VentanaPrestamos(QWidget *parent)
    : QWidget(parent, Qt::Window), rolUsuario("Administrador") {
    setWindowTitle("BiblioTrack - Gestion de Prestamos, Devoluciones y Moras");
    resize(1060, 700);
    construirUI();
    recargarDatos();
}

void VentanaPrestamos::setRolUsuario(const std::string& rol) {
    rolUsuario = rol;
    bool esAdmin = (rolUsuario == "Administrador" || rolUsuario == "administrador");
    if (btnAnularPrestamo != nullptr) {
        btnAnularPrestamo->setEnabled(esAdmin);
        btnAnularPrestamo->setToolTip(esAdmin
            ? "Anular prestamo con autorizacion"
            : "Operacion restringida: requiere rol Administrador");
    }
}

void VentanaPrestamos::construirUI() {
    auto *mainLayout = new QVBoxLayout(this);
    auto *lblTitulo = new QLabel("<h2>Modulo de Prestamos, Devoluciones, Mora y Reversion</h2>", this);
    mainLayout->addWidget(lblTitulo);

    auto *tabs = new QTabWidget(this);

    auto *tabNuevo = new QWidget(tabs);
    auto *layoutNuevo = new QVBoxLayout(tabNuevo);

    auto *grpCabecera = new QGroupBox("1. Datos Generales del Prestamo", tabNuevo);
    auto *formCab = new QFormLayout(grpCabecera);

    cmbLector = new QComboBox(grpCabecera);
    dateSalida = new QDateEdit(QDate::currentDate(), grpCabecera);
    dateSalida->setCalendarPopup(true);
    dateSalida->setDisplayFormat("yyyy-MM-dd");

    dateVencimiento = new QDateEdit(QDate::currentDate().addDays(7), grpCabecera);
    dateVencimiento->setCalendarPopup(true);
    dateVencimiento->setDisplayFormat("yyyy-MM-dd");

    dblTarifaMora = new QDoubleSpinBox(grpCabecera);
    dblTarifaMora->setRange(0.0, 5000.0);
    dblTarifaMora->setPrefix("L. ");
    dblTarifaMora->setValue(15.00);

    formCab->addRow("Lector Solicitante:", cmbLector);
    formCab->addRow("Fecha de Salida:", dateSalida);
    formCab->addRow("Fecha de Vencimiento:", dateVencimiento);
    formCab->addRow("Tarifa Diaria de Mora (por ejemplar):", dblTarifaMora);
    layoutNuevo->addWidget(grpCabecera);

    auto *grpItems = new QGroupBox("2. Seleccion Multiple de Ejemplares", tabNuevo);
    auto *layoutItems = new QVBoxLayout(grpItems);

    auto *filaAdd = new QHBoxLayout();
    cmbEjemplar = new QComboBox(grpItems);
    spnCantidadPrestamo = new QSpinBox(grpItems);
    spnCantidadPrestamo->setRange(1, 100);
    btnAgregarItem = new QPushButton("Agregar al Prestamo", grpItems);
    btnQuitarItem = new QPushButton("Quitar Seleccionado", grpItems);

    filaAdd->addWidget(new QLabel("Ejemplar:", grpItems));
    filaAdd->addWidget(cmbEjemplar, 2);
    filaAdd->addWidget(new QLabel("Cant:", grpItems));
    filaAdd->addWidget(spnCantidadPrestamo);
    filaAdd->addWidget(btnAgregarItem);
    filaAdd->addWidget(btnQuitarItem);
    layoutItems->addLayout(filaAdd);

    tablaCarrito = new QTableWidget(grpItems);
    tablaCarrito->setColumnCount(5);
    tablaCarrito->setHorizontalHeaderLabels({
        "Codigo", "Titulo", "Cantidad", "Val. Rep. Unit.", "Subtotal Reposicion"
    });
    tablaCarrito->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaCarrito->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaCarrito->setSelectionBehavior(QAbstractItemView::SelectRows);
    layoutItems->addWidget(tablaCarrito);

    lblResumenCarrito = new QLabel("Total ejemplares: 0 | Valor de reposicion asegurado: L. 0.00", grpItems);
    layoutItems->addWidget(lblResumenCarrito);
    layoutNuevo->addWidget(grpItems);

    auto *filaConfirmar = new QHBoxLayout();
    chkSimularFallo = new QCheckBox("Simular fallo de escritura (Prueba Rollback)", tabNuevo);
    btnConfirmarPrestamo = new QPushButton("Registrar Prestamo y Emitir Comprobante Unico", tabNuevo);
    btnConfirmarPrestamo->setMinimumHeight(38);
    filaConfirmar->addWidget(chkSimularFallo);
    filaConfirmar->addStretch();
    filaConfirmar->addWidget(btnConfirmarPrestamo);
    layoutNuevo->addLayout(filaConfirmar);

    tabs->addTab(tabNuevo, "1. Nuevo Prestamo");

    auto *tabGestion = new QWidget(tabs);
    auto *layoutGestion = new QVBoxLayout(tabGestion);

    tablaPrestamos = new QTableWidget(tabGestion);
    tablaPrestamos->setColumnCount(8);
    tablaPrestamos->setHorizontalHeaderLabels({
        "Comprobante", "Lector", "Salida", "Vencimiento", "Pendientes", "Mora Acum.", "Pago Mora", "Estado"
    });
    tablaPrestamos->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaPrestamos->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaPrestamos->setSelectionBehavior(QAbstractItemView::SelectRows);
    tablaPrestamos->setSelectionMode(QAbstractItemView::SingleSelection);
    layoutGestion->addWidget(tablaPrestamos);

    lblInfoSeleccion = new QLabel("Seleccione un prestamo de la tabla superior para ver su detalle y operar.", tabGestion);
    layoutGestion->addWidget(lblInfoSeleccion);

    tablaDetallesPrestamo = new QTableWidget(tabGestion);
    tablaDetallesPrestamo->setColumnCount(5);
    tablaDetallesPrestamo->setHorizontalHeaderLabels({
        "Codigo Ejemplar", "Titulo", "Prestados", "Devueltos", "Pendientes"
    });
    tablaDetallesPrestamo->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tablaDetallesPrestamo->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tablaDetallesPrestamo->setSelectionBehavior(QAbstractItemView::SelectRows);
    tablaDetallesPrestamo->setSelectionMode(QAbstractItemView::SingleSelection);
    layoutGestion->addWidget(tablaDetallesPrestamo);

    auto *filaAcciones = new QHBoxLayout();
    dateDevolucionReal = new QDateEdit(QDate::currentDate(), tabGestion);
    dateDevolucionReal->setCalendarPopup(true);
    dateDevolucionReal->setDisplayFormat("yyyy-MM-dd");

    spnCantidadDevolver = new QSpinBox(tabGestion);
    spnCantidadDevolver->setRange(1, 100);

    btnDevolverItem = new QPushButton("Devolver Ejemplar Seleccionado", tabGestion);
    btnPagarMora = new QPushButton("Registrar Pago de Mora", tabGestion);
    btnAnularPrestamo = new QPushButton("Anular Prestamo (Autorizado)", tabGestion);
    btnVerComprobante = new QPushButton("Ver Comprobante TXT", tabGestion);

    filaAcciones->addWidget(new QLabel("Fecha Dev.:", tabGestion));
    filaAcciones->addWidget(dateDevolucionReal);
    filaAcciones->addWidget(new QLabel("Cant.:", tabGestion));
    filaAcciones->addWidget(spnCantidadDevolver);
    filaAcciones->addWidget(btnDevolverItem);
    filaAcciones->addWidget(btnPagarMora);
    filaAcciones->addWidget(btnAnularPrestamo);
    filaAcciones->addWidget(btnVerComprobante);

    layoutGestion->addLayout(filaAcciones);
    tabs->addTab(tabGestion, "2. Devoluciones, Moras y Anulaciones");

    mainLayout->addWidget(tabs);

    connect(btnAgregarItem, &QPushButton::clicked, this, &VentanaPrestamos::agregarItemCarrito);
    connect(btnQuitarItem, &QPushButton::clicked, this, &VentanaPrestamos::quitarItemCarrito);
    connect(btnConfirmarPrestamo, &QPushButton::clicked, this, &VentanaPrestamos::confirmarPrestamo);
    connect(tablaPrestamos, &QTableWidget::cellClicked, this, &VentanaPrestamos::seleccionarPrestamoTabla);
    connect(btnDevolverItem, &QPushButton::clicked, this, &VentanaPrestamos::devolverEjemplarSeleccionado);
    connect(btnPagarMora, &QPushButton::clicked, this, &VentanaPrestamos::pagarMoraSeleccionada);
    connect(btnAnularPrestamo, &QPushButton::clicked, this, &VentanaPrestamos::anularPrestamoSeleccionado);
    connect(btnVerComprobante, &QPushButton::clicked, this, &VentanaPrestamos::verComprobanteSeleccionado);
}

void VentanaPrestamos::recargarDatos() {
    std::string err1, err2, err3;
    if (!Archivos::cargarPrestamos(prestamos, err1)) {
        QMessageBox::warning(this, "Archivo Danado", QString::fromStdString(err1));
    }
    if (!Archivos::cargarEjemplares(ejemplares, err2)) {
        QMessageBox::warning(this, "Archivo Danado", QString::fromStdString(err2));
    }
    if (!Archivos::cargarLectores(lectores, err3)) {
        QMessageBox::warning(this, "Archivo Danado", QString::fromStdString(err3));
    }
    refrescarCombos();
    refrescarTablaCarrito();
    refrescarTablaPrestamos();
}

void VentanaPrestamos::refrescarCombos() {
    cmbLector->clear();
    for (int i = 0; i < lectores.tamano(); ++i) {
        const Lector& l = lectores[i];
        QString estadoStr = l.isActivo() ? "ACTIVO" : "BLOQUEADO";
        QString texto = QString::fromStdString(l.getCodigo() + " - " + l.getNombre()) + " [" + estadoStr + "]";
        cmbLector->addItem(texto, QString::fromStdString(l.getCodigo()));
    }

    cmbEjemplar->clear();
    for (int i = 0; i < ejemplares.tamano(); ++i) {
        const Ejemplar& e = ejemplares[i];
        if (!e.isActivo()) continue;
        QString texto = QString::fromStdString(e.getCodigo() + " - " + e.getTitulo()) +
                        " | Disponibles: " + QString::number(e.getCantidadDisponible());
        cmbEjemplar->addItem(texto, QString::fromStdString(e.getCodigo()));
    }
}

void VentanaPrestamos::agregarItemCarrito() {
    if (cmbEjemplar->count() == 0) {
        QMessageBox::warning(this, "Catalogo Vacio", "No hay ejemplares registrados.");
        return;
    }

    std::string codEj = cmbEjemplar->currentData().toString().toStdString();
    int cantSolicitada = spnCantidadPrestamo->value();

    const Ejemplar* ptrEj = nullptr;
    for (int i = 0; i < ejemplares.tamano(); ++i) {
        if (ejemplares[i].getCodigo() == codEj) {
            ptrEj = ejemplares.obtenerPtr(i);
            break;
        }
    }
    if (ptrEj == nullptr) return;

    // Verificar disponibilidad acumulada en carrito + nueva solicitud
    int yaEnCarrito = 0;
    for (int i = 0; i < carritoActual.tamano(); ++i) {
        if (carritoActual[i].codigoEjemplar == codEj) {
            yaEnCarrito = carritoActual[i].cantidadPrestada;
            break;
        }
    }

    if (ptrEj->getCantidadDisponible() <= 0 || (yaEnCarrito + cantSolicitada) > ptrEj->getCantidadDisponible()) {
        QMessageBox::warning(this, "Sin Disponibilidad",
                             "La cantidad solicitada supera la disponibilidad real (" +
                             QString::number(ptrEj->getCantidadDisponible()) + " disponibles).");
        return;
    }

    // Agregar o sumar al carrito
    bool actualizado = false;
    for (int i = 0; i < carritoActual.tamano(); ++i) {
        DetallePrestamo* det = carritoActual.obtenerPtr(i);
        if (det != nullptr && det->codigoEjemplar == codEj) {
            det->cantidadPrestada += cantSolicitada;
            actualizado = true;
            break;
        }
    }
    if (!actualizado) {
        DetallePrestamo nuevo;
        nuevo.codigoEjemplar = codEj;
        nuevo.tituloEjemplar = ptrEj->getTitulo();
        nuevo.cantidadPrestada = cantSolicitada;
        nuevo.cantidadDevuelta = 0;
        nuevo.valorReposicionUnitario = ptrEj->getValorReposicion();
        carritoActual.agregar(nuevo);
    }

    refrescarTablaCarrito();
}

void VentanaPrestamos::quitarItemCarrito() {
    int row = tablaCarrito->currentRow();
    if (row < 0 || row >= carritoActual.tamano()) return;
    carritoActual.eliminarEn(row);
    refrescarTablaCarrito();
}

void VentanaPrestamos::refrescarTablaCarrito() {
    tablaCarrito->setRowCount(carritoActual.tamano());
    int totalUnidades = 0;
    double totalValor = 0.0;

    for (int i = 0; i < carritoActual.tamano(); ++i) {
        const DetallePrestamo& d = carritoActual[i];
        double sub = d.cantidadPrestada * d.valorReposicionUnitario;
        totalUnidades += d.cantidadPrestada;
        totalValor += sub;

        tablaCarrito->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(d.codigoEjemplar)));
        tablaCarrito->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(d.tituloEjemplar)));
        tablaCarrito->setItem(i, 2, new QTableWidgetItem(QString::number(d.cantidadPrestada)));
        tablaCarrito->setItem(i, 3, new QTableWidgetItem("L. " + QString::number(d.valorReposicionUnitario, 'f', 2)));
        tablaCarrito->setItem(i, 4, new QTableWidgetItem("L. " + QString::number(sub, 'f', 2)));
    }

    lblResumenCarrito->setText("Total ejemplares: " + QString::number(totalUnidades) +
                               " | Valor de reposicion asegurado: L. " + QString::number(totalValor, 'f', 2));
}

void VentanaPrestamos::confirmarPrestamo() {
    if (cmbLector->count() == 0) {
        QMessageBox::warning(this, "Sin Lectores", "No hay lectores registrados.");
        return;
    }
    if (carritoActual.estaVacia()) {
        QMessageBox::warning(this, "Detalle Vacio", "Agregue al menos un ejemplar al prestamo.");
        return;
    }

    std::string codLector = cmbLector->currentData().toString().toStdString();
    const Lector* ptrLector = nullptr;
    for (int i = 0; i < lectores.tamano(); ++i) {
        if (lectores[i].getCodigo() == codLector) {
            ptrLector = lectores.obtenerPtr(i);
            break;
        }
    }
    if (ptrLector == nullptr || !ptrLector->isActivo()) {
        QMessageBox::critical(this, "Lector Bloqueado",
                              "Operacion rechazada: el lector seleccionado se encuentra BLOQUEADO o inactivo.");
        return;
    }

    if (dateVencimiento->date() < dateSalida->date()) {
        QMessageBox::warning(this, "Fechas Invalidas",
                             "La fecha de vencimiento no puede ser anterior a la fecha de salida.");
        return;
    }

    Prestamo* nuevoPrestamoPtr = new Prestamo();
    nuevoPrestamoPtr->setNumeroComprobante(Archivos::generarSiguienteNumeroComprobante(prestamos));
    nuevoPrestamoPtr->setCodigoLector(ptrLector->getCodigo());
    nuevoPrestamoPtr->setNombreLector(ptrLector->getNombre());
    nuevoPrestamoPtr->setFechaSalida(dateSalida->date().toString("yyyy-MM-dd").toStdString());
    nuevoPrestamoPtr->setFechaVencimiento(dateVencimiento->date().toString("yyyy-MM-dd").toStdString());
    nuevoPrestamoPtr->setTarifaDiariaMora(dblTarifaMora->value());
    nuevoPrestamoPtr->setEstado(EstadoPrestamo::ACTIVO);

    for (int i = 0; i < carritoActual.tamano(); ++i) {
        nuevoPrestamoPtr->agregarDetalle(carritoActual[i]);
    }

    std::string rutaComprobante, mensajeError;
    bool simular = chkSimularFallo->isChecked();
    bool exito = Archivos::registrarPrestamoAtomico(
        prestamos, ejemplares, *nuevoPrestamoPtr, rutaComprobante, mensajeError, simular
    );

    QString numComp = QString::fromStdString(nuevoPrestamoPtr->getNumeroComprobante());
    delete nuevoPrestamoPtr;
    nuevoPrestamoPtr = nullptr;

    if (!exito) {
        QMessageBox::critical(this, "Error / Rollback Aplicado", QString::fromStdString(mensajeError));
        return;
    }

    carritoActual.limpiar();
    refrescarTablaCarrito();
    refrescarCombos();
    refrescarTablaPrestamos();

    QMessageBox::information(this, "Prestamo Confirmado",
                             "Prestamo registrado con exito.\nComprobante generado: " + numComp +
                             "\nRuta: " + QString::fromStdString(rutaComprobante));
}

void VentanaPrestamos::refrescarTablaPrestamos() {
    tablaPrestamos->setRowCount(prestamos.tamano());
    for (int i = 0; i < prestamos.tamano(); ++i) {
        const Prestamo& p = prestamos[i];
        tablaPrestamos->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(p.getNumeroComprobante())));
        tablaPrestamos->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(p.getCodigoLector() + " - " + p.getNombreLector())));
        tablaPrestamos->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(p.getFechaSalida())));
        tablaPrestamos->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(p.getFechaVencimiento())));
        tablaPrestamos->setItem(i, 4, new QTableWidgetItem(QString::number(p.totalEjemplaresPendientes()) + " / " + QString::number(p.totalEjemplaresPrestados())));
        tablaPrestamos->setItem(i, 5, new QTableWidgetItem("L. " + QString::number(p.getMoraAcumulada(), 'f', 2)));
        QString pagoStr = (p.getMoraAcumulada() <= 0.0) ? "N/A" : (p.isMoraPagada() ? "PAGADA" : "PENDIENTE");
        tablaPrestamos->setItem(i, 6, new QTableWidgetItem(pagoStr));
        tablaPrestamos->setItem(i, 7, new QTableWidgetItem(QString::fromStdString(p.getEstadoTexto())));
    }
    tablaDetallesPrestamo->setRowCount(0);
}

int VentanaPrestamos::obtenerIndicePrestamoSeleccionado() const {
    int row = tablaPrestamos->currentRow();
    if (row < 0 || row >= prestamos.tamano()) return -1;
    return row;
}

void VentanaPrestamos::seleccionarPrestamoTabla(int row, int) {
    refrescarDetallesPrestamo(row);
}

void VentanaPrestamos::refrescarDetallesPrestamo(int idxPrestamo) {
    if (idxPrestamo < 0 || idxPrestamo >= prestamos.tamano()) {
        tablaDetallesPrestamo->setRowCount(0);
        return;
    }

    const Prestamo& p = prestamos[idxPrestamo];
    lblInfoSeleccion->setText("Comprobante: " + QString::fromStdString(p.getNumeroComprobante()) +
                              " | Tarifa Mora: L. " + QString::number(p.getTarifaDiariaMora(), 'f', 2) +
                              "/dia | Estado: " + QString::fromStdString(p.getEstadoTexto()));

    const auto& dets = p.getDetalles();
    tablaDetallesPrestamo->setRowCount(dets.tamano());
    for (int i = 0; i < dets.tamano(); ++i) {
        tablaDetallesPrestamo->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(dets[i].codigoEjemplar)));
        tablaDetallesPrestamo->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(dets[i].tituloEjemplar)));
        tablaDetallesPrestamo->setItem(i, 2, new QTableWidgetItem(QString::number(dets[i].cantidadPrestada)));
        tablaDetallesPrestamo->setItem(i, 3, new QTableWidgetItem(QString::number(dets[i].cantidadDevuelta)));
        tablaDetallesPrestamo->setItem(i, 4, new QTableWidgetItem(QString::number(dets[i].pendientesPorDevolver())));
    }
}

void VentanaPrestamos::devolverEjemplarSeleccionado() {
    int idxP = obtenerIndicePrestamoSeleccionado();
    if (idxP < 0) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un prestamo de la lista.");
        return;
    }

    int idxDet = tablaDetallesPrestamo->currentRow();
    if (idxDet < 0) {
        QMessageBox::warning(this, "Seleccion", "Seleccione un ejemplar de la tabla de detalles.");
        return;
    }

    Prestamo copiaPrestamo = prestamos[idxP];
    if (copiaPrestamo.getEstado() == EstadoPrestamo::DEVUELTO ||
        copiaPrestamo.getEstado() == EstadoPrestamo::ANULADO) {
        QMessageBox::warning(this, "Operacion No Permitida",
                             "Este prestamo ya fue cerrado o anulado. No se permiten devoluciones duplicadas.");
        return;
    }

    const DetallePrestamo& det = copiaPrestamo.getDetalles()[idxDet];
    int cantDevolver = spnCantidadDevolver->value();
    if (cantDevolver > det.pendientesPorDevolver()) {
        QMessageBox::warning(this, "Cantidad Excedida",
                             "Solo quedan " + QString::number(det.pendientesPorDevolver()) +
                             " unidades pendientes de devolver.");
        return;
    }

    QDate fVenc = QDate::fromString(QString::fromStdString(copiaPrestamo.getFechaVencimiento()), "yyyy-MM-dd");
    QDate fDev = dateDevolucionReal->date();
    int diasAtraso = 0;
    if (fVenc.isValid() && fDev > fVenc) {
        diasAtraso = static_cast<int>(fVenc.daysTo(fDev));
    }

    double moraGenerada = 0.0;
    std::string fechaDevStr = fDev.toString("yyyy-MM-dd").toStdString();
    if (!copiaPrestamo.registrarDevolucionItem(det.codigoEjemplar, cantDevolver, diasAtraso, fechaDevStr, moraGenerada)) {
        QMessageBox::warning(this, "Error", "No fue posible procesar la devolucion.");
        return;
    }

    std::string errMsg;
    if (!Archivos::registrarDevolucionAtomica(prestamos, ejemplares, copiaPrestamo,
                                             det.codigoEjemplar, det.tituloEjemplar,
                                             cantDevolver, moraGenerada, errMsg, false)) {
        QMessageBox::critical(this, "Error", QString::fromStdString(errMsg));
        return;
    }

    refrescarCombos();
    refrescarTablaPrestamos();
    tablaPrestamos->selectRow(idxP);
    refrescarDetallesPrestamo(idxP);

    QString msg = "Devolucion registrada y disponibilidad restituida.\nDias de atraso: " +
                  QString::number(diasAtraso) + "\nMora generada en esta devolucion: L. " +
                  QString::number(moraGenerada, 'f', 2);
    QMessageBox::information(this, "Devolucion Exitosa", msg);
}

void VentanaPrestamos::pagarMoraSeleccionada() {
    int idxP = obtenerIndicePrestamoSeleccionado();
    if (idxP < 0) return;

    Prestamo* ptr = prestamos.obtenerPtr(idxP);
    if (ptr == nullptr) return;

    if (ptr->getMoraAcumulada() <= 0.0) {
        QMessageBox::information(this, "Sin Mora", "Este prestamo no tiene mora acumulada.");
        return;
    }
    if (ptr->isMoraPagada()) {
        QMessageBox::warning(this, "Cobro Duplicado Evitado", "La mora de este prestamo ya fue cobrada anteriormente.");
        return;
    }

    auto resp = QMessageBox::question(this, "Confirmar Cobro de Mora",
                                      "Confirmar el cobro de L. " +
                                      QString::number(ptr->getMoraAcumulada(), 'f', 2) +
                                      " para el comprobante " +
                                      QString::fromStdString(ptr->getNumeroComprobante()) + "?");
    if (resp != QMessageBox::Yes) return;

    ptr->registrarPagoMora();
    Archivos::guardarPrestamos(prestamos);
    std::string rutaDummy;
    Archivos::generarComprobanteTXT(*ptr, rutaDummy);
    Archivos::registrarBitacora("PRESTAMOS", "PAGO_MORA",
                                ptr->getNumeroComprobante() + " L. " + std::to_string(ptr->getMoraAcumulada()));

    refrescarTablaPrestamos();
    tablaPrestamos->selectRow(idxP);
    refrescarDetallesPrestamo(idxP);
    QMessageBox::information(this, "Pago Registrado", "Pago de mora asentado correctamente.");
}

void VentanaPrestamos::anularPrestamoSeleccionado() {
    int idxP = obtenerIndicePrestamoSeleccionado();
    if (idxP < 0) return;

    Prestamo copia = prestamos[idxP];
    if (rolUsuario != "Administrador" && rolUsuario != "administrador") {
        QMessageBox::warning(this, "Permiso Denegado",
                             "El rol Operador no tiene autorizacion para anular prestamos.");
        return;
    }

    if (copia.getEstado() == EstadoPrestamo::ANULADO || copia.getEstado() == EstadoPrestamo::DEVUELTO) {
        QMessageBox::warning(this, "No Anulable", "No se puede anular un prestamo ya devuelto o anulado.");
        return;
    }

    bool okPass = false;
    QString clave = QInputDialog::getText(this, "Autorizacion Requerida",
                                          "Ingrese clave de autorizacion (Admin: admin123):",
                                          QLineEdit::Password, "", &okPass);
    if (!okPass || clave != "admin123") {
        QMessageBox::critical(this, "Acceso Denegado", "Clave de autorizacion incorrecta.");
        return;
    }

    bool okMotivo = false;
    QString motivo = QInputDialog::getText(this, "Motivo de Anulacion",
                                           "Describa el motivo de la anulacion:",
                                           QLineEdit::Normal, "", &okMotivo);
    if (!okMotivo || motivo.trimmed().isEmpty()) {
        QMessageBox::warning(this, "Motivo Requerido", "Debe indicar un motivo para conservar en el historial.");
        return;
    }

    copia.marcarAnulado(motivo.trimmed().toStdString());
    std::string errMsg;
    if (!Archivos::anularPrestamoAtomico(prestamos, ejemplares, copia, errMsg, false)) {
        QMessageBox::critical(this, "Error", QString::fromStdString(errMsg));
        return;
    }

    refrescarCombos();
    refrescarTablaPrestamos();
    tablaPrestamos->selectRow(idxP);
    refrescarDetallesPrestamo(idxP);
    QMessageBox::information(this, "Prestamo Anulado",
                             "El prestamo fue anulado y los ejemplares pendientes fueron restituidos al catalogo.");
}

void VentanaPrestamos::verComprobanteSeleccionado() {
    int idxP = obtenerIndicePrestamoSeleccionado();
    if (idxP < 0) return;

    std::string ruta;
    Archivos::generarComprobanteTXT(prestamos[idxP], ruta);

    QFile file(QString::fromStdString(ruta));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Error", "No se pudo abrir el archivo de comprobante.");
        return;
    }
    QTextStream in(&file);
    QString contenido = in.readAll();
    file.close();

    QMessageBox msg(this);
    msg.setWindowTitle("Comprobante " + QString::fromStdString(prestamos[idxP].getNumeroComprobante()));
    msg.setText(contenido);
    msg.setFont(QFont("Courier New", 9));
    msg.exec();
}
