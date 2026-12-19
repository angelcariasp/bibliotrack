#ifndef LECTORES_H
#define LECTORES_H

#include <string>

class Lector {
private:
    std::string codigo;
    std::string identidad;
    std::string nombre;
    std::string telefono;
    std::string correo;
    bool activo;

public:
    Lector();
    Lector(const std::string& codigo, const std::string& identidad, const std::string& nombre,
           const std::string& telefono, const std::string& correo, bool activo = true);

    std::string getCodigo() const;
    std::string getIdentidad() const;
    std::string getNombre() const;
    std::string getTelefono() const;
    std::string getCorreo() const;
    bool isActivo() const;

    void setCodigo(const std::string& val);
    void setIdentidad(const std::string& val);
    void setNombre(const std::string& val);
    void setTelefono(const std::string& val);
    void setCorreo(const std::string& val);
    void setActivo(bool val);
};

#endif // LECTORES_H
