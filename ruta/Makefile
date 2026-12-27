AVISOS = -std=c11 -Wall -Wextra -Werror

# Con detección de errores de memoria y de cuentas indefinidas
check: pruebas.c ruta.c ruta.h
	$(CC) $(AVISOS) -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -o pruebas pruebas.c ruta.c -lm
	./pruebas

# Lo mismo optimizado, para ver los tiempos reales
rapido: pruebas.c ruta.c ruta.h
	$(CC) $(AVISOS) -O2 -o pruebas pruebas.c ruta.c -lm
	./pruebas

.PHONY: check rapido
