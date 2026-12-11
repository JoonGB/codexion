*Este proyecto ha sido creado como parte del currículo de 42 por tulogin.*

# Codexion

## Descripción

Codexion es una simulación de concurrencia inspirada en el problema de los filósofos
comensales. Varias personas que programan se sientan en una mesa circular con tantos
dongles USB como personas (uno entre cada par). Compilar requiere **dos dongles a la
vez** (el izquierdo y el derecho). Cada persona alterna **compilar → depurar →
refactorizar** y se **agota** (*burned out*) si no empieza a compilar dentro de
`time_to_burnout` ms desde el inicio de su última compilación (o del arranque).

Tras soltarse, cada dongle queda inutilizable durante `dongle_cooldown` ms. Cada dongle
tiene su propio **mutex**, su propia **variable de condición** y su propia **cola de
prioridad (min-heap implementado a mano)**. Cuando varias personas piden el mismo dongle,
se concede según el scheduler:

- `fifo`: gana la petición que llegó antes.
- `edf` (*Earliest Deadline First*): gana quien tiene el deadline más próximo
  (`last_compile + time_to_burnout`).

La simulación termina cuando alguien se agota (se imprime `burned out` en menos de 10 ms)
o cuando todos han compilado `number_of_compiles_required` veces.

### Estructura

| Archivo | Responsabilidad |
|---|---|
| `main.c` | Crea los hilos (personas + monitor), suelta la barrera de arranque, espera y limpia. |
| `parse.c` / `init.c` | Validación estricta de argumentos; memoria, mutex y condiciones. |
| `heap.c` | Min-heap binario de peticiones (`heap_push`, `heap_remove`). |
| `queue.c` | Prioridad de cada petición (`request_key`), encolado y estado de un dongle (`dongle_status`). |
| `dongle.c` | Toma atómica de los dos dongles (`acquire_dongles`) y devolución con cooldown. |
| `routine.c` | Ciclo de vida de cada persona y barrera de arranque (`wait_start`). |
| `monitor.c` | Hilo que detecta agotamientos y el fin de la simulación. |
| `log.c` / `utils.c` | Salida serializada y cambios de estado; reloj y esperas. |

## Instrucciones

```
cd coders
make
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

Se compila con `cc -Wall -Wextra -Werror -pthread`. Reglas: `all`, `clean`, `fclean`,
`re` (sin relink). Los 8 argumentos son obligatorios y deben ser enteros no negativos
(`number_of_coders >= 1`); el scheduler es `fifo` o `edf`.

```
./codexion 5 800 200 200 200 3 50 fifo   # viable: termina sin agotamientos
./codexion 5 700 200 100 100 4 0 edf     # margen estrecho: edf no agota a nadie
./codexion 1 400 100 100 100 3 0 fifo    # un solo dongle: se agota a los 400 ms
./codexion 4 310 200 100 100 10 0 edf    # inviable: burned out a ~310 ms
```

Cada línea del log es `timestamp_in_ms X mensaje`, con X entre 1 y `number_of_coders`.

## Recursos

- `man pthread_create`, `pthread_mutex_lock`, `pthread_cond_wait`, `pthread_cond_timedwait`
- E. W. Dijkstra, *Hierarchical Ordering of Sequential Processes* (filósofos comensales)
- A. Silberschatz et al., *Operating System Concepts* (sincronización e interbloqueo)
- C. L. Liu y J. W. Layland, *Scheduling Algorithms for Multiprogramming in a
  Hard-Real-Time Environment* (base teórica de EDF)
- Coffman, Elphick, Shoshani, *System Deadlocks* (las cuatro condiciones)
- Tutorial POSIX threads de LLNL: https://hpc-tutorials.llnl.gov/posix/

**Uso de IA**: se ha usado Claude (Anthropic) para diseñar la arquitectura, escribir el
código y sus comentarios, razonar sobre el interbloqueo y la inanición, comparar
alternativas de diseño midiendo su comportamiento, redactar el Makefile y este README, y
crear y ejecutar pruebas (escenarios viables e inviables, casos límite, pruebas
aleatorias, ThreadSanitizer, AddressSanitizer y norminette). El código ha sido revisado,
comprendido y validado antes de incorporarse.

## Blocking cases handled

- **Interbloqueo (condiciones de Coffman)**: se rompe **hold and wait**. Una persona coge
  sus dos dongles **a la vez o ninguno**: bloquea los mutex de ambos dongles (siempre el
  de índice menor primero, así dos personas nunca se bloquean entre sí), comprueba con los
  dos bloqueados que ambos están disponibles y los toma en una única operación indivisible.
  Si no puede, suelta uno de los mutex y duerme solo en el del dongle que se lo impide:
  nunca se duerme con un segundo mutex tomado y nunca se sostiene un dongle esperando
  otro.
- **Inanición**: cada dongle atiende a sus peticiones por prioridad (min-heap). Una persona
  se anuncia en las colas de sus dos dongles con **una única clave** (fifo: el instante de
  la petición; edf: su deadline) y no puede coger un dongle mientras haya en su cola una
  petición **estrictamente** más prioritaria. La petición más prioritaria de todas nunca
  está bloqueada por prioridad: solo espera a que se liberen sus dongles, que ocupan
  personas que están compilando y acabarán. Con claves iguales (todos los deadlines
  coinciden al arrancar) nadie bloquea a nadie, así que todas pueden arrancar a la vez.
  Con `edf`, ninguna petición menos urgente puede adelantarse a una más urgente.
- **Cooldown**: al devolverse, cada dongle guarda `ready_at = ahora + dongle_cooldown` y
  no se concede antes. Quien espera duerme con `pthread_cond_timedwait` hasta el
  **instante exacto** en que acaba (nadie señala el paso del tiempo).
- **Arranque**: todos los hilos esperan en una **barrera de arranque**, de modo que el
  reloj de burnout empieza a la vez para todos. Además, con 2 o más personas los ids
  **impares esperan 1 ms**: los pares nunca son vecinos, así que cogen sus dos dongles a la
  vez. Si todos pidieran en el mismo instante, con `fifo` la petición más antigua de cada
  par bloquearía a su vecino aunque aún no pudiera avanzar, y compilarían de uno en uno
  (medido: con 20 y 100 personas, sin el escalonado, `fifo` se agota en 12 de 12
  ejecuciones; con él, en 0 de 12).
- **Detección precisa de agotamiento**: el monitor revisa cada 0,5 ms. Decide con el lock
  de la persona tomado, así que si estaba a punto de empezar a compilar nunca se declara
  un agotamiento falso. El mensaje sale muy por debajo del límite de 10 ms.
- **Log serializado**: todo mensaje pasa por un mutex de salida que también protege el
  flag `stopped`; "comprobar que no se ha parado e imprimir" es una única operación, así
  que no sale nada tras `burned out`.
- **Una sola persona**: hay un único dongle; lo toma, nunca puede compilar y se agota a
  `time_to_burnout` ms.
- **Parada limpia**: al parar se hace `broadcast` en cada dongle, todos los hilos
  despiertan, se hace `join` y se libera todo (sin fugas ni *data races*, verificado con
  AddressSanitizer y ThreadSanitizer). Antes de dormir se comprueba `stopped` con el mutex
  del dongle tomado, así no se pierde el despertar de la parada.

## Thread synchronization mechanisms

- **Un `pthread_mutex_t` por dongle** protege el estado de ese dongle: `taken`, `ready_at` y
  su cola de prioridad. Ejemplo de carrera evitada: dos vecinos que ven a la vez el dongle
  libre no pueden cogerlo los dos, porque comprobar `taken` y ponerlo a 1 ocurre con los
  mutex de ambos dongles tomados.
- **Un `pthread_cond_t` por dongle**: quien no puede coger sus dongles duerme en la
  condición del que se lo impide (`pthread_cond_wait`, o `pthread_cond_timedwait` hasta el
  fin del cooldown) dentro de un bucle que reevalúa todo tras cada despertar (inmune a
  despertares espurios). `release_dongle` hace `broadcast` al devolverlo.
- **Un mutex por persona (`lock`)** protege `last_compile` y `compiles`, que escribe la
  persona y lee el monitor.
- **Un mutex de salida (`print`)** serializa `printf` y protege `stopped` y el estado de
  las personas.
- **Barrera de arranque**: una condición (`start_cond`, asociada al mutex `print`) y un
  flag `ready`. Cada hilo duerme en un `while (!ready)` hasta que `main` ha creado todos
  los hilos, fija el instante cero y hace `broadcast`.
- **Orden de bloqueo**: los mutex de dongle van primero (si son dos, el de índice menor
  antes) y después `print`; el lock de una persona nunca se tiene a la vez que un mutex de
  dongle. Así no hay ciclos entre mutex.
- **Monitor ↔ personas**: el monitor lee `last_compile`/`compiles` solo bajo el lock de
  cada persona. Para despertar a quien duerme en un dongle toma el mutex de ese dongle
  antes del `broadcast`, de modo que ningún despertar se pierde.
