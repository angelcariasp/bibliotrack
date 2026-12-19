#include "Lectores.h"

Lector::Lector() : activo(true) {}

Lector::Lector(const std::string& codigo, const std::string& identidad, const std::string& nombre,
               const std::string& telefono, const std::string& correo, bool activo)
    : codigo(codigo), identidad(identidad), nombre(nombre),
      telefono(telefono), correo(correo), activo(activo) {}

std::string Lector::getCodigo() const { return codigo; }
std::string Lector::getIdentidad() const { return identidad; }
std::string Lector::getNombre() const { return nombre; }
std::string Lector::getTelefono() const { return telefono; }
std::string Lector::getCorreo() const { return correo; }
bool Lector::isActivo() const { return activo; }

void Lector::setCodigo(const std::string& val) { codigo = val; }
void Lector::setIdentidad(const std::string& val) { identidad = val; }
void Lector::setNombre(const std::string& val) { nombre = val; }
void Lector::setTelefono(const std::string& val) { telefono = val; }
void Lector::setCorreo(const std::string& val) { correo = val; }
void Lector::setActivo(bool val) { activo = val; }
