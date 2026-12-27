# GIRO

**Gestión de repartos para negocios que entregan todos los días:** pedidos, rutas, cobros, cuentas corrientes y seguimiento en vivo de quien reparte. Una sola app para web y Android.

### ▶ Probalo sin crear cuenta

| [**Ver como administrador**](https://girorepartos.com.ar/?demo=admin) | [**Ver como repartidor**](https://girorepartos.com.ar/?demo=repartidor) |
|---|---|

Cada visitante recibe su propia copia de una empresa inventada, con dos meses de historia y dos repartidores en la calle. Se pueden cargar pedidos, cobrar y entregar: a las 12 horas se borra.

![Pantalla de inicio: entregas del día, ventas y deudas](img/hoy.jpg)

## Qué resuelve

Una panadería que reparte a cincuenta clientes arma los pedidos de memoria, anota lo que le deben en un cuaderno y no sabe por dónde anda el reparto. Con GIRO:

- **El reparto se arma solo** con lo que cada cliente lleva siempre y los pedidos sueltos del día.
- **El repartidor sigue una ruta ordenada**, marca cada visita, cobra y deja el recibo. Si se queda sin señal sigue trabajando, y todo se manda cuando vuelve.
- **El dueño ve el mapa en vivo**, cuánto se cobró y quién debe.

| Mapa en vivo | Armado del reparto |
|---|---|
| ![Mapa con los repartidores en la calle](img/mapa.jpg) | ![Armado del reparto del día](img/repartos.jpg) |

**La vista del repartidor**, pensada para usar con una mano:

![Ruta, mapa y cobro en el celular](img/repartidor.jpg)

## Cómo está hecho

```mermaid
flowchart LR
    App["App Flutter<br/>web y Android"] -->|"REST y WebSocket"| API["API FastAPI<br/>Python 3.12"]
    API --> Dominio["Dominio<br/>Python puro"]
    Dominio -->|puertos| BD[("PostgreSQL")]
    Dominio -->|puertos| C["Motor en C<br/>plata, stock y rutas"]
    Dominio -->|puertos| OSRM["OSRM<br/>distancias por calle"]
```

| | |
|---|---|
| **App** | Flutter, Provider, OpenStreetMap |
| **API** | FastAPI, SQLAlchemy, Alembic, arquitectura hexagonal |
| **Motor** | C, llamado con `ctypes` |
| **Producción** | Fly.io (API), Neon (PostgreSQL), Hostinger (web) |
| **Automatización** | GitHub Actions: tests, dependencias vulnerables y copias de seguridad |

### Decisiones que vale la pena contar

- **La plata se calcula en centavos enteros, en C.** El motor imputa cada pago a la deuda más vieja y valida el stock. Un respaldo en Python tiene que dar lo mismo, y un test los compara.
- **Un cobro no se registra dos veces.** Cada uno lleva una clave que se genera una sola vez en el teléfono y se repite en los reintentos, así que perder la señal en el medio no duplica nada. El saldo se cambia con la fila bloqueada, y se prueba con cobros simultáneos contra PostgreSQL.
- **El dominio no conoce el framework.** La lógica de negocio es Python puro y recibe interfaces: no importa FastAPI ni SQLAlchemy.
- **Varias empresas en la misma base, sin mezclarse.** Un test recorre las rutas de la API intentando abrir datos de otra empresa, y una ruta nueva lo hace fallar hasta que se la clasifica.
- **Rastreo con la pantalla apagada.** En Android corre aparte de la app, con su propia conexión, y se recupera solo de los cortes.
- **Las copias de seguridad se prueban.** Cada día se hace una, se restaura en una base descartable y recién después se cifra y se guarda.

### Tests

- **Más de 600 en el backend**, incluidos los de concurrencia. La integración continua exige 80 % de cobertura.
- **Más de 340 en la app**: pantallas con un servidor falso, letra grande y accesibilidad.
- **Tres recorridos completos** con un robot que maneja la app en Chrome contra una API real.

## Una parte del código

El código completo es privado porque GIRO es un producto. **Lo muestro con gusto en una entrevista.**

En [`ruta/`](ruta) está la pieza que decide en qué orden conviene visitar a los clientes, separada del motor para poder leerla y probarla sola:

- **Hasta 14 puntos**, el recorrido óptimo exacto, con programación dinámica (Held-Karp).
- **Con más**, prueba varias salidas y mejora cada recorrido con 2-opt y or-opt. Con 40 puntos al azar queda un 14 % más corto que yendo siempre al más cercano.
- **Sirve para calles de una mano:** ir de A a B puede costar distinto que volver.
- **No hace falta decirle dónde terminar**, ni siquiera dónde empezar.

```bash
make -C ruta check     # contra fuerza bruta y con detección de errores de memoria
make -C ruta rapido    # optimizado, para ver los tiempos
```

## Estado

En producción, en beta cerrada: las cuentas nuevas se crean a pedido.

---

Hecho por **Tonny Romano** · [GitHub](https://github.com/NAntonioRomano)

© 2026. Todos los derechos reservados: el código se puede leer, no reutilizar.
