#ifndef EJEMPLARES_H
#define EJEMPLARES_H

#include <string>

class Ejemplar {
private:
    std::string codigo;
    std::string titulo;
    std::string autor;
    std::string categoria;
    std::string isbn;
    double valorReposicion;
    int cantidadTotal;
    int cantidadDisponible;
    int minimoDisponible;
    std::string codigoEditorial;
    bool activo;

public:
    Ejemplar();
    Ejemplar(const std::string& codigo, const std::string& titulo, const std::string& autor,
             const std::string& categoria, const std::string& isbn, double valorReposicion,
             int cantidadTotal, int cantidadDisponible, int minimoDisponible,
             const std::string& codigoEditorial, bool activo = true);

    std::string getCodigo() const;
    std::string getTitulo() const;
    std::string getAutor() const;
    std::string getCategoria() const;
    std::string getIsbn() const;
    double getValorReposicion() const;
    int getCantidadTotal() const;
    int getCantidadDisponible() const;
    int getMinimoDisponible() const;
    std::string getCodigoEditorial() const;
    bool isActivo() const;

    void setCodigo(const std::string& val);
    void setTitulo(const std::string& val);
    void setAutor(const std::string& val);
    void setCategoria(const std::string& val);
    void setIsbn(const std::string& val);
    void setValorReposicion(double val);
    void setCantidadTotal(int val);
    void setCantidadDisponible(int val);
    void setMinimoDisponible(int val);
    void setCodigoEditorial(const std::string& val);
    void setActivo(bool val);

    bool reducirDisponibilidad(int cantidad);
    bool restituirDisponibilidad(int cantidad);
    void registrarAdquisicion(int cantidad);
};

#endif
