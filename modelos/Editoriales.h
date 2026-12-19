#ifndef EDITORIALES_H
#define EDITORIALES_H

#include <string>
#include "modulos/ColeccionDinamica.h"

struct RegistroAdquisicion {
    std::string fecha;
    std::string codigoEjemplar;
    std::string tituloEjemplar;
    int cantidadAdquirida = 0;
    double costoUnitario = 0.0;
    std::string observaciones;
};

class Editorial {
private:
    std::string codigo;
    std::string nombre;
    std::string contacto;
    std::string telefono;
    std::string correo;
    bool activo = true;

    ColeccionDinamica<std::string> publicacionesAsociadas;
    ColeccionDinamica<RegistroAdquisicion> historialAdquisiciones;

public:
    Editorial() = default;
    Editorial(const std::string& codigo, const std::string& nombre,
              const std::string& contacto, const std::string& telefono,
              const std::string& correo, bool activo = true)
        : codigo(codigo), nombre(nombre), contacto(contacto),
        telefono(telefono), correo(correo), activo(activo) {}

    const std::string& getCodigo() const   { return codigo; }
    const std::string& getNombre() const   { return nombre; }
    const std::string& getContacto() const { return contacto; }
    const std::string& getTelefono() const { return telefono; }
    const std::string& getCorreo() const   { return correo; }
    bool isActivo() const                  { return activo; }

    void setCodigo(const std::string& val)   { codigo = val; }
    void setNombre(const std::string& val)   { nombre = val; }
    void setContacto(const std::string& val) { contacto = val; }
    void setTelefono(const std::string& val) { telefono = val; }
    void setCorreo(const std::string& val)   { correo = val; }
    void setActivo(bool val)                 { activo = val; }

    bool tienePublicacionAsociada(const std::string& codigoEjemplar) const;
    bool asociarPublicacion(const std::string& codigoEjemplar);
    const ColeccionDinamica<std::string>& getPublicacionesAsociadas() const {
        return publicacionesAsociadas;
    }
    ColeccionDinamica<std::string>& getPublicacionesAsociadasMutable() {
        return publicacionesAsociadas;
    }

    void agregarAdquisicion(const RegistroAdquisicion& adq);
    const ColeccionDinamica<RegistroAdquisicion>& getHistorialAdquisiciones() const {
        return historialAdquisiciones;
    }
    ColeccionDinamica<RegistroAdquisicion>& getHistorialAdquisicionesMutable() {
        return historialAdquisiciones;
    }
};

#endif