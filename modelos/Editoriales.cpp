#include "Editoriales.h"

bool Editorial::tienePublicacionAsociada(const std::string& codigoEjemplar) const {
    for (int i = 0; i < publicacionesAsociadas.tamano(); ++i) {
        if (publicacionesAsociadas[i] == codigoEjemplar)
            return true;
    }
    return false;
}

bool Editorial::asociarPublicacion(const std::string& codigoEjemplar) {
    if (codigoEjemplar.empty() || tienePublicacionAsociada(codigoEjemplar))
        return false;

    publicacionesAsociadas.agregar(codigoEjemplar);
    return true;
}

void Editorial::agregarAdquisicion(const RegistroAdquisicion& adq) {
    historialAdquisiciones.agregar(adq);
    asociarPublicacion(adq.codigoEjemplar);
}