#include "ruta.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// Camino abierto: arranca en un punto y no vuelve. Con pocas paradas da el
// óptimo exacto; con más, vecino más cercano mejorado con 2-opt y or-opt.

#define COSTO(i, j) c[(size_t)(i) * n + (j)]
#define MEJORA_MINIMA 1e-9

// Programación dinámica sobre subconjuntos (Held-Karp)
static int ruta_exacta(const double *c, int n, int inicio, int *ruta) {
    size_t estados = (size_t)1 << n;
    double *mejor = malloc(estados * n * sizeof(double));
    signed char *previo = malloc(estados * n);
    if (!mejor || !previo) {
        free(mejor);
        free(previo);
        return ERROR_INVALID_DATA;
    }
    for (size_t k = 0; k < estados * n; k++) mejor[k] = INFINITY;
    mejor[((size_t)1 << inicio) * n + inicio] = 0.0;

    for (size_t visitados = 0; visitados < estados; visitados++) {
        if (!(visitados >> inicio & 1)) continue;
        for (int ultimo = 0; ultimo < n; ultimo++) {
            double base = mejor[visitados * n + ultimo];
            if (base == INFINITY) continue;
            for (int j = 0; j < n; j++) {
                if (visitados >> j & 1) continue;
                size_t destino = (visitados | (size_t)1 << j) * n + j;
                double costo = base + COSTO(ultimo, j);
                if (costo < mejor[destino]) {
                    mejor[destino] = costo;
                    previo[destino] = (signed char)ultimo;
                }
            }
        }
    }

    size_t visitados = estados - 1;
    int ultimo = 0;
    for (int j = 1; j < n; j++)
        if (mejor[visitados * n + j] < mejor[visitados * n + ultimo]) ultimo = j;
    for (int lugar = n - 1; lugar > 0; lugar--) {
        ruta[lugar] = ultimo;
        int anterior = previo[visitados * n + ultimo];
        visitados &= ~((size_t)1 << ultimo);
        ultimo = anterior;
    }
    ruta[0] = inicio;
    free(mejor);
    free(previo);
    return STATUS_OK;
}

// Da vuelta tramos mientras mejore. La posición 0 no se toca.
static int dos_opt(const double *c, int n, int *ruta) {
    int mejoro = 0;
    for (int i = 1; i < n - 1; i++) {
        double directo = 0.0, inverso = 0.0;
        for (int j = i + 1; j < n; j++) {
            directo += COSTO(ruta[j - 1], ruta[j]);
            inverso += COSTO(ruta[j], ruta[j - 1]);
            double antes = COSTO(ruta[i - 1], ruta[i]) + directo;
            double despues = COSTO(ruta[i - 1], ruta[j]) + inverso;
            if (j + 1 < n) {
                antes += COSTO(ruta[j], ruta[j + 1]);
                despues += COSTO(ruta[i], ruta[j + 1]);
            }
            if (despues < antes - MEJORA_MINIMA) {
                for (int a = i, b = j; a < b; a++, b--) {
                    int t = ruta[a];
                    ruta[a] = ruta[b];
                    ruta[b] = t;
                }
                double t = directo;
                directo = inverso;
                inverso = t;
                mejoro = 1;
            }
        }
    }
    return mejoro;
}

// Reubica un tramo de 1 a 3 paradas donde más convenga.
static int mover_tramo(const double *c, int n, int *ruta, int *resto) {
    for (int largo = 1; largo <= 3; largo++) {
        for (int i = 1; i + largo <= n; i++) {
            int tramo[3];
            int primera = ruta[i], ultima = ruta[i + largo - 1];
            double ahorro = COSTO(ruta[i - 1], primera);
            if (i + largo < n)
                ahorro += COSTO(ultima, ruta[i + largo]) - COSTO(ruta[i - 1], ruta[i + largo]);

            int m = n - largo;
            memcpy(resto, ruta, i * sizeof(int));
            memcpy(resto + i, ruta + i + largo, (m - i) * sizeof(int));
            int donde = 0;
            double menor = ahorro - MEJORA_MINIMA;
            for (int k = 1; k <= m; k++) {
                if (k == i) continue;
                double extra = COSTO(resto[k - 1], primera);
                if (k < m) extra += COSTO(ultima, resto[k]) - COSTO(resto[k - 1], resto[k]);
                if (extra < menor) {
                    menor = extra;
                    donde = k;
                }
            }
            if (donde) {
                memcpy(tramo, ruta + i, largo * sizeof(int));
                memcpy(ruta, resto, donde * sizeof(int));
                memcpy(ruta + donde, tramo, largo * sizeof(int));
                memcpy(ruta + donde + largo, resto + donde, (m - donde) * sizeof(int));
                return 1;
            }
        }
    }
    return 0;
}

// Prueba salir hacia cada una de las paradas más cercanas y se queda con la
// mejor: una sola salida puede atascarse en un recorrido mediocre.
static int ruta_aproximada(const double *c, int n, int inicio, int *ruta) {
    int *prueba = malloc(n * sizeof(int));
    int *resto = malloc(n * sizeof(int));
    char *usada = malloc(n);
    char *salida = calloc(n, 1);
    int estado = ERROR_INVALID_DATA;
    double menor = INFINITY;
    if (!prueba || !resto || !usada || !salida) goto fin;

    for (int intento = 0; intento < RUTA_SALIDAS && intento < n - 1; intento++) {
        memset(usada, 0, n);
        prueba[0] = inicio;
        usada[inicio] = 1;
        for (int lugar = 1; lugar < n; lugar++) {
            int proxima = -1;
            for (int j = 0; j < n; j++) {
                if (usada[j] || (lugar == 1 && salida[j])) continue;
                if (proxima < 0 || COSTO(prueba[lugar - 1], j) < COSTO(prueba[lugar - 1], proxima))
                    proxima = j;
            }
            if (lugar == 1) salida[proxima] = 1;
            usada[proxima] = 1;
            prueba[lugar] = proxima;
        }
        // El tope evita dar vueltas por redondeo; en la práctica converge antes
        for (int vuelta = 0; vuelta < 20 * n; vuelta++)
            if (!dos_opt(c, n, prueba) && !mover_tramo(c, n, prueba, resto)) break;

        double total = 0.0;
        for (int k = 1; k < n; k++) total += COSTO(prueba[k - 1], prueba[k]);
        if (total < menor) {
            menor = total;
            memcpy(ruta, prueba, n * sizeof(int));
            estado = STATUS_OK;
        }
    }
fin:
    free(prueba);
    free(resto);
    free(usada);
    free(salida);
    return estado;
}

int order_stops(const double *costos, int n, int inicio, int *ruta) {
    if (!costos || !ruta || n < 1 || n > RUTA_MAX_PUNTOS || inicio < -1 || inicio >= n)
        return ERROR_INVALID_DATA;
    for (size_t k = 0; k < (size_t)n * n; k++)
        if (!isfinite(costos[k])) return ERROR_INVALID_DATA;

    if (inicio >= 0) {
        if (n == 1) {
            ruta[0] = 0;
            return STATUS_OK;
        }
        return n <= RUTA_MAX_EXACTO ? ruta_exacta(costos, n, inicio, ruta)
                                    : ruta_aproximada(costos, n, inicio, ruta);
    }

    // Sin inicio fijo se agrega un punto ficticio a costo 0 de todos
    int m = n + 1;
    double *c = calloc((size_t)m * m, sizeof(double));
    int *con_ficticio = malloc(m * sizeof(int));
    int estado = ERROR_INVALID_DATA;
    if (c && con_ficticio) {
        for (int i = 0; i < n; i++)
            memcpy(c + (size_t)(i + 1) * m + 1, costos + (size_t)i * n, n * sizeof(double));
        estado = m <= RUTA_MAX_EXACTO ? ruta_exacta(c, m, 0, con_ficticio)
                                      : ruta_aproximada(c, m, 0, con_ficticio);
        if (estado == STATUS_OK)
            for (int k = 0; k < n; k++) ruta[k] = con_ficticio[k + 1] - 1;
    }
    free(c);
    free(con_ficticio);
    return estado;
}
