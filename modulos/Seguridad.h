#ifndef SEGURIDAD_H
#define SEGURIDAD_H

#include <string>
#include <cstdint>
#include "modelos/Usuario.h"
#include "modulos/ColeccionDinamica.h"

class Seguridad {
public:
    static constexpr int MAX_INTENTOS_FALLIDOS = 3;
    static constexpr int SEGUNDOS_BLOQUEO_TEMPORAL = 30;

    Seguridad() = default;

    static std::string generarSal();
    static std::string calcularHashConSal(const std::string& password, const std::string& salt);

    static bool inicializarUsuariosPorDefecto();
    static bool cargarUsuarios(ColeccionDinamica<Usuario>& lista, std::string& errorOut);
    static bool guardarUsuarios(const ColeccionDinamica<Usuario>& lista);

    static bool autenticar(const std::string& username, const std::string& password,
                           Usuario& usuarioAutenticadoOut, std::string& mensajeOut);

    static bool registrarUsuario(const std::string& username, const std::string& nombreCompleto,
                                 const std::string& rol, const std::string& password,
                                 std::string& mensajeOut);
    static bool actualizarUsuario(const std::string& username, const std::string& nombreCompleto,
                                  const std::string& rol, bool activo,
                                  std::string& mensajeOut);
    static bool cambiarContrasena(const std::string& username, const std::string& nuevaPassword,
                                  std::string& mensajeOut);
    static bool desbloquearUsuario(const std::string& username, std::string& mensajeOut);

private:
    static int buscarIndicePorUsername(const ColeccionDinamica<Usuario>& lista, const std::string& username);
    static int contarAdministradoresActivos(const ColeccionDinamica<Usuario>& lista);
};

#endif
