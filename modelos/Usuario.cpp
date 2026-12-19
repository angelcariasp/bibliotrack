#include "Usuario.h"
#include <ctime>

Usuario::Usuario()
    : activo(true), intentosFallidos(0), bloqueadoHastaEpoch(0) {}

Usuario::Usuario(const std::string& username, const std::string& nombreCompleto,
                 const std::string& rol, const std::string& salt,
                 const std::string& hashContrasena, bool activo,
                 int intentosFallidos, std::int64_t bloqueadoHastaEpoch)
    : username(username), nombreCompleto(nombreCompleto), rol(rol),
      salt(salt), hashContrasena(hashContrasena), activo(activo),
      intentosFallidos(intentosFallidos), bloqueadoHastaEpoch(bloqueadoHastaEpoch) {}

std::string Usuario::getUsername() const { return username; }
std::string Usuario::getNombreCompleto() const { return nombreCompleto; }
std::string Usuario::getRol() const { return rol; }
std::string Usuario::getSalt() const { return salt; }
std::string Usuario::getHashContrasena() const { return hashContrasena; }
bool Usuario::isActivo() const { return activo; }
int Usuario::getIntentosFallidos() const { return intentosFallidos; }
std::int64_t Usuario::getBloqueadoHastaEpoch() const { return bloqueadoHastaEpoch; }

void Usuario::setUsername(const std::string& val) { username = val; }
void Usuario::setNombreCompleto(const std::string& val) { nombreCompleto = val; }
void Usuario::setRol(const std::string& val) { rol = val; }
void Usuario::setSalt(const std::string& val) { salt = val; }
void Usuario::setHashContrasena(const std::string& val) { hashContrasena = val; }
void Usuario::setActivo(bool val) { activo = val; }
void Usuario::setIntentosFallidos(int val) { intentosFallidos = val; }
void Usuario::setBloqueadoHastaEpoch(std::int64_t val) { bloqueadoHastaEpoch = val; }

bool Usuario::isBloqueadoTemporalmente() const {
    if (bloqueadoHastaEpoch <= 0) return false;
    std::int64_t ahora = static_cast<std::int64_t>(std::time(nullptr));
    return ahora < bloqueadoHastaEpoch;
}

int Usuario::segundosRestantesBloqueo() const {
    if (bloqueadoHastaEpoch <= 0) return 0;
    std::int64_t ahora = static_cast<std::int64_t>(std::time(nullptr));
    if (ahora >= bloqueadoHastaEpoch) return 0;
    return static_cast<int>(bloqueadoHastaEpoch - ahora);
}
