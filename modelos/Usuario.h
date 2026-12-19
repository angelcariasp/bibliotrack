#ifndef USUARIO_H
#define USUARIO_H

#include <string>
#include <cstdint>

class Usuario {
private:
    std::string username;
    std::string nombreCompleto;
    std::string rol;
    std::string salt;
    std::string hashContrasena;
    bool activo;
    int intentosFallidos;
    std::int64_t bloqueadoHastaEpoch;

public:
    Usuario();
    Usuario(const std::string& username, const std::string& nombreCompleto,
            const std::string& rol, const std::string& salt,
            const std::string& hashContrasena, bool activo = true,
            int intentosFallidos = 0, std::int64_t bloqueadoHastaEpoch = 0);

    std::string getUsername() const;
    std::string getNombreCompleto() const;
    std::string getRol() const;
    std::string getSalt() const;
    std::string getHashContrasena() const;
    bool isActivo() const;
    int getIntentosFallidos() const;
    std::int64_t getBloqueadoHastaEpoch() const;

    void setUsername(const std::string& val);
    void setNombreCompleto(const std::string& val);
    void setRol(const std::string& val);
    void setSalt(const std::string& val);
    void setHashContrasena(const std::string& val);
    void setActivo(bool val);
    void setIntentosFallidos(int val);
    void setBloqueadoHastaEpoch(std::int64_t val);

    bool isBloqueadoTemporalmente() const;
    int segundosRestantesBloqueo() const;
};

#endif