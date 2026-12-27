#include "ruta.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX 60
#define VERIFICAR(x) \
    do { if (!(x)) { printf("FALLA en la línea %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static double c[MAX * MAX];
static unsigned semilla = 7;

static double azar(void) {
    semilla = semilla * 1103515245u + 12345u;
    return (semilla >> 8) / 16777216.0;
}

// Asimétrica, como las calles: ir no cuesta lo mismo que volver
static void ciudad(int n) {
    double x[MAX], y[MAX];
    for (int i = 0; i < n; i++) x[i] = azar(), y[i] = azar();
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            c[i * n + j] = i == j ? 0 : hypot(x[i] - x[j], y[i] - y[j]) * (1 + 0.3 * azar());
}

static double costo(const int *ruta, int n) {
    double total = 0;
    for (int k = 1; k < n; k++) total += c[ruta[k - 1] * n + ruta[k]];
    return total;
}

// Prueba todos los órdenes posibles
static double fuerza_bruta(int *ruta, int lugar, int n) {
    if (lugar == n) return costo(ruta, n);
    double mejor = INFINITY;
    for (int k = lugar; k < n; k++) {
        int t = ruta[lugar]; ruta[lugar] = ruta[k]; ruta[k] = t;
        mejor = fmin(mejor, fuerza_bruta(ruta, lugar + 1, n));
        t = ruta[lugar]; ruta[lugar] = ruta[k]; ruta[k] = t;
    }
    return mejor;
}

static void visita_todo(const int *ruta, int n) {
    char vista[MAX] = {0};
    for (int k = 0; k < n; k++) {
        VERIFICAR(ruta[k] >= 0 && ruta[k] < n && !vista[ruta[k]]);
        vista[ruta[k]] = 1;
    }
}

static void el_exacto_es_el_optimo(void) {
    int ruta[MAX], orden[MAX];
    for (int vez = 0; vez < 200; vez++) {
        int n = 1 + vez % 8;
        ciudad(n);
        for (int i = 0; i < n; i++) orden[i] = i;
        VERIFICAR(order_stops(c, n, 0, ruta) == STATUS_OK);
        visita_todo(ruta, n);
        VERIFICAR(ruta[0] == 0);
        VERIFICAR(fabs(costo(ruta, n) - fuerza_bruta(orden, 1, n)) < 1e-9);
        VERIFICAR(order_stops(c, n, -1, ruta) == STATUS_OK);
        visita_todo(ruta, n);
        VERIFICAR(fabs(costo(ruta, n) - fuerza_bruta(orden, 0, n)) < 1e-9);
    }
    puts("ok  hasta 14 puntos da el óptimo (contra fuerza bruta, 200 ciudades de hasta 8)");
}

static void el_aproximado_mejora_al_vecino_mas_cercano(void) {
    int ruta[MAX], codiciosa[MAX], n = 40;
    double suma = 0, suma_codiciosa = 0;
    for (int vez = 0; vez < 100; vez++) {
        ciudad(n);
        VERIFICAR(order_stops(c, n, 0, ruta) == STATUS_OK);
        visita_todo(ruta, n);
        VERIFICAR(ruta[0] == 0);
        char usada[MAX] = {1};
        codiciosa[0] = 0;
        for (int k = 1; k < n; k++) {
            int p = -1;
            for (int j = 0; j < n; j++)
                if (!usada[j] && (p < 0 || c[codiciosa[k - 1] * n + j] < c[codiciosa[k - 1] * n + p])) p = j;
            usada[codiciosa[k] = p] = 1;
        }
        VERIFICAR(costo(ruta, n) <= costo(codiciosa, n) + 1e-9);
        suma += costo(ruta, n);
        suma_codiciosa += costo(codiciosa, n);
    }
    printf("ok  con 40 puntos, %.0f%% más corta que yendo siempre al más cercano\n",
           100 * (1 - suma / suma_codiciosa));
}

static void rechaza_datos_invalidos(void) {
    int ruta[MAX];
    ciudad(4);
    VERIFICAR(order_stops(c, 0, -1, ruta) == ERROR_INVALID_DATA);
    VERIFICAR(order_stops(c, 4, 4, ruta) == ERROR_INVALID_DATA);
    VERIFICAR(order_stops(c, RUTA_MAX_PUNTOS + 1, 0, ruta) == ERROR_INVALID_DATA);
    VERIFICAR(order_stops(NULL, 4, 0, ruta) == ERROR_INVALID_DATA);
    c[3] = NAN;
    VERIFICAR(order_stops(c, 4, 0, ruta) == ERROR_INVALID_DATA);
    puts("ok  rechaza datos inválidos");
}

static double milisegundos(int n) {
    int ruta[MAX];
    ciudad(n);
    clock_t t = clock();
    for (int vez = 0; vez < 20; vez++) order_stops(c, n, 0, ruta);
    return 1000.0 * (clock() - t) / CLOCKS_PER_SEC / 20;
}

int main(void) {
    el_exacto_es_el_optimo();
    el_aproximado_mejora_al_vecino_mas_cercano();
    rechaza_datos_invalidos();
    printf("    tiempo: %.1f ms con 14 puntos (exacto), %.1f ms con 40\n", milisegundos(14), milisegundos(40));
}
