#ifndef COLECCIONDINAMICA_H
#define COLECCIONDINAMICA_H

#include <stdexcept>

template <typename T>
class ColeccionDinamica {
private:
    T* datos;
    int cantidad;
    int capacidad;

    void redimensionar(int nuevaCapacidad) {
        if (nuevaCapacidad <= capacidad) return;
        T* nuevoArreglo = new T[nuevaCapacidad];
        for (int i = 0; i < cantidad; ++i) {
            nuevoArreglo[i] = datos[i];
        }
        delete[] datos;
        datos = nuevoArreglo;
        capacidad = nuevaCapacidad;
    }

    void copiarDesde(const ColeccionDinamica<T>& otra) {
        capacidad = (otra.capacidad > 0) ? otra.capacidad : 4;
        cantidad = otra.cantidad;
        datos = new T[capacidad];
        for (int i = 0; i < cantidad; ++i) {
            datos[i] = otra.datos[i];
        }
    }

public:
    explicit ColeccionDinamica(int capacidadInicial = 4)
        : datos(nullptr), cantidad(0), capacidad(capacidadInicial > 0 ? capacidadInicial : 4) {
        datos = new T[capacidad];
    }

    ColeccionDinamica(const ColeccionDinamica<T>& otra)
        : datos(nullptr), cantidad(0), capacidad(4) {
        copiarDesde(otra);
    }

    ColeccionDinamica<T>& operator=(const ColeccionDinamica<T>& otra) {
        if (this != &otra) {
            delete[] datos;
            datos = nullptr;
            copiarDesde(otra);
        }
        return *this;
    }

    ~ColeccionDinamica() {
        delete[] datos;
        datos = nullptr;
        cantidad = 0;
        capacidad = 0;
    }

    void agregar(const T& elemento) {
        if (cantidad >= capacidad) {
            redimensionar(capacidad * 2);
        }
        datos[cantidad] = elemento;
        ++cantidad;
    }

    bool eliminarEn(int indice) {
        if (indice < 0 || indice >= cantidad) return false;
        for (int i = indice; i < cantidad - 1; ++i) {
            datos[i] = datos[i + 1];
        }
        --cantidad;
        return true;
    }

    void limpiar() {
        delete[] datos;
        capacidad = 4;
        cantidad = 0;
        datos = new T[capacidad];
    }

    T* obtenerPtr(int indice) {
        if (indice < 0 || indice >= cantidad) return nullptr;
        return &datos[indice];
    }

    const T* obtenerPtr(int indice) const {
        if (indice < 0 || indice >= cantidad) return nullptr;
        return &datos[indice];
    }

    T& operator[](int indice) {
        if (indice < 0 || indice >= cantidad) {
            throw std::out_of_range("Indice fuera de rango en ColeccionDinamica");
        }
        return datos[indice];
    }

    const T& operator[](int indice) const {
        if (indice < 0 || indice >= cantidad) {
            throw std::out_of_range("Indice fuera de rango en ColeccionDinamica");
        }
        return datos[indice];
    }

    int tamano() const { return cantidad; }
    int capacidadActual() const { return capacidad; }
    bool estaVacia() const { return cantidad == 0; }
};

#endif
