#include "Seguridad.h"
#include "modulos/Archivos.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>
#include <ctime>
#include <cstring>
#include <filesystem>

namespace fs = std::filesystem;

namespace {
std::string rutaArchivoUsuarios() {
    return Archivos::rutaDatos() + "/usuarios.dat";
}

void escribirStringBin(std::ofstream& out, const std::string& str) {
    uint32_t len = static_cast<uint32_t>(str.size());
    out.write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0) {
        out.write(str.data(), len);
    }
}

bool leerStringBin(std::ifstream& in, std::string& str) {
    uint32_t len = 0;
    if (!in.read(reinterpret_cast<char*>(&len), sizeof(len))) return false;
    if (len > 1000000) return false;
    str.assign(len, '\0');
    if (len > 0 && !in.read(&str[0], len)) return false;
    return true;
}

uint64_t fnv1a64(const std::string& data, uint64_t seed) {
    uint64_t hash = 14695981039346656037ULL ^ seed;
    for (unsigned char c : data) {
        hash ^= static_cast<uint64_t>(c);
        hash *= 1099511628211ULL;
    }
    return hash;
}
} // namespace

std::string Seguridad::generarSal() {
    std::random_device rd;
    std::mt19937_64 gen(rd() ^ static_cast<uint64_t>(std::time(nullptr)));
    uint64_t r1 = gen();
    uint64_t r2 = gen();

    std::ostringstream oss;
    oss << std::hex << std::setfill('0') << std::setw(16) << r1 << std::setw(16) << r2;
    return oss.str();
}

std::string Seguridad::calcularHashConSal(const std::string& password, const std::string& salt) {
    std::string material = salt + ":" + password + ":" + salt;
    uint64_t h1 = fnv1a64(material, 0x9E3779B97F4A7C15ULL);
    uint64_t h2 = fnv1a64(password + "#" + salt, 0xBF58476D1CE4E5B9ULL);

    for (int i = 0; i < 1000; ++i) {
        h1 = fnv1a64(std::to_string(h1) + salt + std::to_string(i), h2);
        h2 = fnv1a64(std::to_string(h2) + password + std::to_string(i), h1);
    }

    std::ostringstream oss;
    oss << std::hex << std::setfill('0') << std::setw(16) << h1 << std::setw(16) << h2;
    return oss.str();
}

bool Seguridad::guardarUsuarios(const ColeccionDinamica<Usuario>& lista) {
    Archivos::inicializarDirectorios();
    std::string rutaFinal = rutaArchivoUsuarios();
    std::string rutaTmp = rutaFinal + ".tmp";

    std::ofstream out(rutaTmp, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    const char firma[4] = {'U', 'S', 'R', '1'};
    out.write(firma, 4);
    int32_t total = lista.tamano();
    out.write(reinterpret_cast<const char*>(&total), sizeof(total));

    for (int i = 0; i < total; ++i) {
        const Usuario& u = lista[i];
        escribirStringBin(out, u.getUsername());
        escribirStringBin(out, u.getNombreCompleto());
        escribirStringBin(out, u.getRol());
        escribirStringBin(out, u.getSalt());
        escribirStringBin(out, u.getHashContrasena());

        bool act = u.isActivo();
        int32_t intentos = u.getIntentosFallidos();
        int64_t bloq = u.getBloqueadoHastaEpoch();

        out.write(reinterpret_cast<const char*>(&act), sizeof(act));
        out.write(reinterpret_cast<const char*>(&intentos), sizeof(intentos));
        out.write(reinterpret_cast<const char*>(&bloq), sizeof(bloq));
    }

    bool ok = out.good();
    out.close();
    if (!ok) {
        std::error_code ec;
        fs::remove(rutaTmp, ec);
        return false;
    }

    std::error_code ec;
    if (fs::exists(rutaFinal, ec)) {
        fs::remove(rutaFinal, ec);
    }
    fs::rename(rutaTmp, rutaFinal, ec);
    return !ec;
}

bool Seguridad::cargarUsuarios(ColeccionDinamica<Usuario>& lista, std::string& errorOut) {
    lista.limpiar();
    std::string ruta = rutaArchivoUsuarios();
    if (!fs::exists(ruta)) return true;

    std::ifstream in(ruta, std::ios::binary);
    if (!in.is_open()) {
        errorOut = "No se pudo abrir usuarios.dat";
        return false;
    }

    char firma[4] = {0};
    int32_t total = 0;
    if (!in.read(firma, 4) || std::strncmp(firma, "USR1", 4) != 0 ||
        !in.read(reinterpret_cast<char*>(&total), sizeof(total)) || total < 0 || total > 10000) {
        errorOut = "Encabezado invalido o archivo usuarios.dat danado.";
        in.close();
        return false;
    }

    for (int32_t i = 0; i < total; ++i) {
        std::string user, nom, rol, salt, hash;
        bool act = true;
        int32_t intentos = 0;
        int64_t bloq = 0;

        if (!leerStringBin(in, user) || !leerStringBin(in, nom) ||
            !leerStringBin(in, rol) || !leerStringBin(in, salt) ||
            !leerStringBin(in, hash) ||
            !in.read(reinterpret_cast<char*>(&act), sizeof(act)) ||
            !in.read(reinterpret_cast<char*>(&intentos), sizeof(intentos)) ||
            !in.read(reinterpret_cast<char*>(&bloq), sizeof(bloq))) {
            errorOut = "Registro corrupto dentro de usuarios.dat.";
            in.close();
            return false;
        }
        lista.agregar(Usuario(user, nom, rol, salt, hash, act, intentos, bloq));
    }

    in.close();
    return true;
}

bool Seguridad::inicializarUsuariosPorDefecto() {
    Archivos::inicializarDirectorios();
    ColeccionDinamica<Usuario> lista;
    std::string err;
    if (!cargarUsuarios(lista, err)) {
        return false;
    }
    if (!lista.estaVacia()) {
        return true;
    }

    std::string salAdmin = generarSal();
    std::string salOper = generarSal();

    lista.agregar(Usuario("admin", "Administrador General", "Administrador",
                          salAdmin, calcularHashConSal("admin123", salAdmin), true, 0, 0));
    lista.agregar(Usuario("operador", "Operador de Mostrador", "Operador",
                          salOper, calcularHashConSal("oper123", salOper), true, 0, 0));

    if (guardarUsuarios(lista)) {
        Archivos::registrarBitacora("SEGURIDAD", "INIT_USUARIOS",
                                    "Usuarios iniciales creados (admin y operador) con hash+sal.");
        return true;
    }
    return false;
}

int Seguridad::buscarIndicePorUsername(const ColeccionDinamica<Usuario>& lista, const std::string& username) {
    for (int i = 0; i < lista.tamano(); ++i) {
        if (lista[i].getUsername() == username) return i;
    }
    return -1;
}

int Seguridad::contarAdministradoresActivos(const ColeccionDinamica<Usuario>& lista) {
    int count = 0;
    for (int i = 0; i < lista.tamano(); ++i) {
        if (lista[i].isActivo() && lista[i].getRol() == "Administrador") {
            ++count;
        }
    }
    return count;
}

bool Seguridad::autenticar(const std::string& username, const std::string& password,
                           Usuario& usuarioAutenticadoOut, std::string& mensajeOut) {
    inicializarUsuariosPorDefecto();

    if (username.empty() || password.empty()) {
        mensajeOut = "Debe ingresar usuario y contrasena.";
        return false;
    }

    ColeccionDinamica<Usuario> lista;
    std::string err;
    if (!cargarUsuarios(lista, err)) {
        mensajeOut = "Error de seguridad: " + err;
        return false;
    }

    int idx = buscarIndicePorUsername(lista, username);
    if (idx < 0) {
        Archivos::registrarBitacora("SEGURIDAD", "LOGIN_FALLIDO", "Usuario inexistente: " + username);
        mensajeOut = "Credenciales invalidas.";
        return false;
    }

    Usuario* uPtr = lista.obtenerPtr(idx);
    if (!uPtr->isActivo()) {
        Archivos::registrarBitacora("SEGURIDAD", "LOGIN_RECHAZADO", "Usuario desactivado: " + username);
        mensajeOut = "La cuenta esta desactivada. Contacte al administrador.";
        return false;
    }

    if (uPtr->isBloqueadoTemporalmente()) {
        int seg = uPtr->segundosRestantesBloqueo();
        Archivos::registrarBitacora("SEGURIDAD", "INTENTO_EN_BLOQUEO",
                                    "Usuario " + username + " intento ingresar durante bloqueo temporal.");
        mensajeOut = "Cuenta bloqueada temporalmente por intentos fallidos. Espere " +
                     std::to_string(seg) + " segundo(s).";
        return false;
    }

    if (uPtr->getBloqueadoHastaEpoch() > 0 && !uPtr->isBloqueadoTemporalmente()) {
        uPtr->setBloqueadoHastaEpoch(0);
        uPtr->setIntentosFallidos(0);
    }

    std::string hashIngresado = calcularHashConSal(password, uPtr->getSalt());
    if (hashIngresado != uPtr->getHashContrasena()) {
        int nuevosIntentos = uPtr->getIntentosFallidos() + 1;
        uPtr->setIntentosFallidos(nuevosIntentos);

        if (nuevosIntentos >= MAX_INTENTOS_FALLIDOS) {
            std::int64_t hasta = static_cast<std::int64_t>(std::time(nullptr)) + SEGUNDOS_BLOQUEO_TEMPORAL;
            uPtr->setBloqueadoHastaEpoch(hasta);
            guardarUsuarios(lista);

            Archivos::registrarBitacora("SEGURIDAD", "BLOQUEO_TEMPORAL",
                                        "Usuario " + username + " bloqueado por " +
                                        std::to_string(SEGUNDOS_BLOQUEO_TEMPORAL) + "s tras 3 intentos fallidos.");
            mensajeOut = "Has superado los 3 intentos fallidos. Acceso bloqueado por " +
                         std::to_string(SEGUNDOS_BLOQUEO_TEMPORAL) + " segundos.";
        } else {
            guardarUsuarios(lista);
            int restantes = MAX_INTENTOS_FALLIDOS - nuevosIntentos;
            Archivos::registrarBitacora("SEGURIDAD", "LOGIN_FALLIDO",
                                        "Contrasena incorrecta para " + username +
                                        " (intento " + std::to_string(nuevosIntentos) + "/3).");
            mensajeOut = "Contrasena incorrecta. Intentos restantes antes de bloqueo: " +
                         std::to_string(restantes) + ".";
        }
        return false;
    }

    uPtr->setIntentosFallidos(0);
    uPtr->setBloqueadoHastaEpoch(0);
    usuarioAutenticadoOut = *uPtr;
    guardarUsuarios(lista);

    Archivos::registrarBitacora("SEGURIDAD", "INICIO_SESION",
                                "Acceso concedido a " + username + " [" + uPtr->getRol() + "]");
    mensajeOut = "Bienvenido, " + uPtr->getNombreCompleto();
    return true;
}

bool Seguridad::registrarUsuario(const std::string& username, const std::string& nombreCompleto,
                                 const std::string& rol, const std::string& password,
                                 std::string& mensajeOut) {
    if (username.empty() || nombreCompleto.empty() || password.empty()) {
        mensajeOut = "Todos los campos son obligatorios.";
        return false;
    }
    if (password.size() < 4) {
        mensajeOut = "La contrasena debe tener al menos 4 caracteres.";
        return false;
    }
    if (rol != "Administrador" && rol != "Operador") {
        mensajeOut = "Rol invalido. Debe ser Administrador u Operador.";
        return false;
    }

    ColeccionDinamica<Usuario> lista;
    std::string err;
    if (!cargarUsuarios(lista, err)) {
        mensajeOut = err;
        return false;
    }

    if (buscarIndicePorUsername(lista, username) >= 0) {
        mensajeOut = "Ya existe un usuario con el identificador: " + username;
        return false;
    }

    std::string sal = generarSal();
    std::string hash = calcularHashConSal(password, sal);
    lista.agregar(Usuario(username, nombreCompleto, rol, sal, hash, true, 0, 0));

    if (!guardarUsuarios(lista)) {
        mensajeOut = "No se pudo guardar en usuarios.dat.";
        return false;
    }

    Archivos::registrarBitacora("USUARIOS", "REGISTRAR_USUARIO",
                                "Usuario creado: " + username + " (" + rol + ")");
    mensajeOut = "Usuario registrado correctamente con credenciales protegidas.";
    return true;
}

bool Seguridad::actualizarUsuario(const std::string& username, const std::string& nombreCompleto,
                                  const std::string& rol, bool activo,
                                  std::string& mensajeOut) {
    ColeccionDinamica<Usuario> lista;
    std::string err;
    if (!cargarUsuarios(lista, err)) {
        mensajeOut = err;
        return false;
    }

    int idx = buscarIndicePorUsername(lista, username);
    if (idx < 0) {
        mensajeOut = "Usuario no encontrado.";
        return false;
    }

    Usuario* u = lista.obtenerPtr(idx);
    bool eraAdminActivo = (u->isActivo() && u->getRol() == "Administrador");
    bool seraAdminActivo = (activo && rol == "Administrador");

    if (eraAdminActivo && !seraAdminActivo && contarAdministradoresActivos(lista) <= 1) {
        mensajeOut = "No puede desactivar ni quitar privilegios al unico Administrador activo.";
        return false;
    }

    u->setNombreCompleto(nombreCompleto);
    u->setRol(rol);
    u->setActivo(activo);

    if (!guardarUsuarios(lista)) {
        mensajeOut = "Error al actualizar usuarios.dat.";
        return false;
    }

    Archivos::registrarBitacora("USUARIOS", "ACTUALIZAR_USUARIO",
                                "Usuario modificado: " + username + " -> Rol: " + rol +
                                (activo ? " [Activo]" : " [Inactivo]"));
    mensajeOut = "Datos del usuario actualizados.";
    return true;
}

bool Seguridad::cambiarContrasena(const std::string& username, const std::string& nuevaPassword,
                                  std::string& mensajeOut) {
    if (nuevaPassword.size() < 4) {
        mensajeOut = "La nueva contrasena debe tener al menos 4 caracteres.";
        return false;
    }

    ColeccionDinamica<Usuario> lista;
    std::string err;
    if (!cargarUsuarios(lista, err)) {
        mensajeOut = err;
        return false;
    }

    int idx = buscarIndicePorUsername(lista, username);
    if (idx < 0) {
        mensajeOut = "Usuario no encontrado.";
        return false;
    }

    std::string nuevaSal = generarSal();
    lista[idx].setSalt(nuevaSal);
    lista[idx].setHashContrasena(calcularHashConSal(nuevaPassword, nuevaSal));
    lista[idx].setIntentosFallidos(0);
    lista[idx].setBloqueadoHastaEpoch(0);

    if (!guardarUsuarios(lista)) {
        mensajeOut = "No se pudo actualizar la contrasena en usuarios.dat.";
        return false;
    }

    Archivos::registrarBitacora("USUARIOS", "CAMBIO_CLAVE", "Contrasena regenerada con nueva sal para: " + username);
    mensajeOut = "Contrasena actualizada correctamente.";
    return true;
}

bool Seguridad::desbloquearUsuario(const std::string& username, std::string& mensajeOut) {
    ColeccionDinamica<Usuario> lista;
    std::string err;
    if (!cargarUsuarios(lista, err)) {
        mensajeOut = err;
        return false;
    }

    int idx = buscarIndicePorUsername(lista, username);
    if (idx < 0) {
        mensajeOut = "Usuario no encontrado.";
        return false;
    }

    lista[idx].setIntentosFallidos(0);
    lista[idx].setBloqueadoHastaEpoch(0);

    if (!guardarUsuarios(lista)) {
        mensajeOut = "Error al guardar desbloqueo.";
        return false;
    }

    Archivos::registrarBitacora("SEGURIDAD", "DESBLOQUEO_MANUAL", "Cuenta desbloqueada: " + username);
    mensajeOut = "Cuenta desbloqueada y contador de intentos reiniciado.";
    return true;
}
