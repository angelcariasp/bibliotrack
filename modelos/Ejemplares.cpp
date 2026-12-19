#include "Ejemplares.h"

Ejemplar::Ejemplar()
    : valorReposicion(0.0), cantidadTotal(0), cantidadDisponible(0), minimoDisponible(1), activo(true) {}

Ejemplar::Ejemplar(const std::string& codigo, const std::string& titulo, const std::string& autor,
                   const std::string& categoria, const std::string& isbn, double valorReposicion,
                   int cantidadTotal, int cantidadDisponible, int minimoDisponible,
                   const std::string& codigoEditorial, bool activo)
    : codigo(codigo), titulo(titulo), autor(autor), categoria(categoria), isbn(isbn),
      valorReposicion(valorReposicion), cantidadTotal(cantidadTotal),
      cantidadDisponible(cantidadDisponible), minimoDisponible(minimoDisponible),
      codigoEditorial(codigoEditorial), activo(activo) {}

std::string Ejemplar::getCodigo() const { return codigo; }
std::string Ejemplar::getTitulo() const { return titulo; }
std::string Ejemplar::getAutor() const { return autor; }
std::string Ejemplar::getCategoria() const { return categoria; }
std::string Ejemplar::getIsbn() const { return isbn; }
double Ejemplar::getValorReposicion() const { return valorReposicion; }
int Ejemplar::getCantidadTotal() const { return cantidadTotal; }
int Ejemplar::getCantidadDisponible() const { return cantidadDisponible; }
int Ejemplar::getMinimoDisponible() const { return minimoDisponible; }
std::string Ejemplar::getCodigoEditorial() const { return codigoEditorial; }
bool Ejemplar::isActivo() const { return activo; }

void Ejemplar::setCodigo(const std::string& val) { codigo = val; }
void Ejemplar::setTitulo(const std::string& val) { titulo = val; }
void Ejemplar::setAutor(const std::string& val) { autor = val; }
void Ejemplar::setCategoria(const std::string& val) { categoria = val; }
void Ejemplar::setIsbn(const std::string& val) { isbn = val; }
void Ejemplar::setValorReposicion(double val) { valorReposicion = val; }
void Ejemplar::setCantidadTotal(int val) { cantidadTotal = val; }
void Ejemplar::setCantidadDisponible(int val) { cantidadDisponible = val; }
void Ejemplar::setMinimoDisponible(int val) { minimoDisponible = val; }
void Ejemplar::setCodigoEditorial(const std::string& val) { codigoEditorial = val; }
void Ejemplar::setActivo(bool val) { activo = val; }

bool Ejemplar::reducirDisponibilidad(int cantidad) {
    if (cantidad <= 0 || cantidad > cantidadDisponible) return false;
    cantidadDisponible -= cantidad;
    return true;
}

bool Ejemplar::restituirDisponibilidad(int cantidad) {
    if (cantidad <= 0 || (cantidadDisponible + cantidad) > cantidadTotal) return false;
    cantidadDisponible += cantidad;
    return true;
}

void Ejemplar::registrarAdquisicion(int cantidad) {
    if (cantidad > 0) {
        cantidadTotal += cantidad;
        cantidadDisponible += cantidad;
    }
}
