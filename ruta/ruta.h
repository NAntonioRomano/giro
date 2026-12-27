#ifndef RUTA_H
#define RUTA_H

#define STATUS_OK 0
#define ERROR_INVALID_DATA (-1)

#define RUTA_MAX_EXACTO 14  // cada punto más duplica el tiempo y la memoria
#define RUTA_MAX_PUNTOS 2000
#define RUTA_SALIDAS 20     // salidas alternativas que prueba el método aproximado

// costos: matriz n x n por filas; [i][j] = costo de ir de i a j (puede ser asimétrica).
// inicio: desde dónde se arranca, o -1 si es indistinto.
// ruta: recibe los n índices en orden de visita.
int order_stops(const double *costos, int n, int inicio, int *ruta);

#endif
