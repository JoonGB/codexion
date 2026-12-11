/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:46:46 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:46:49 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <sys/time.h>
# include <limits.h>
# include <stdio.h>
# include <stdlib.h>
# include <unistd.h>
# include <string.h>

/*
** QUEUE_CAP: capacidad de la cola de cada dongle. Solo las dos personas que
** se sientan a sus lados pueden pedirlo y cada una tiene como mucho una
** peticion pendiente, asi que nunca hay mas de 2 peticiones en una cola.
*/
# define QUEUE_CAP 2

typedef struct s_sim	t_sim;
typedef struct s_coder	t_coder;

/*
** t_state: lo que esta haciendo una persona. Los cambios de estado pasan
** por change_state() (log.c).
*/
typedef enum e_state
{
	WAITING,
	COMPILING,
	DEBUGGING,
	REFACTORING
}	t_state;

/*
** t_status: estado de un dongle para una persona concreta (ver dongle_status).
*/
typedef enum e_status
{
	AVAILABLE,
	BUSY,
	COOLING
}	t_status;

/*
** t_req: una peticion en la cola de prioridad de un dongle.
** key: con fifo es el instante de la peticion; con edf es el deadline de la
** persona (la misma clave en las dos colas). Gana la clave MENOR.
*/
typedef struct s_req
{
	long	key;
	t_coder	*coder;
}	t_req;

/* t_heap: min-heap binario; la peticion mas prioritaria esta en arr[0]. */
typedef struct s_heap
{
	t_req	arr[QUEUE_CAP];
	int		size;
}	t_heap;

/*
** t_dongle: un dongle. Todo su estado esta protegido por SU mutex.
** - cond:     las personas que esperan este dongle duermen aqui.
** - taken:    1 si alguien lo tiene en la mano.
** - ready_at: instante (ms) en que termina su cooldown.
** - queue:    personas que quieren este dongle, ordenadas por prioridad.
*/
typedef struct s_dongle
{
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	int				taken;
	long			ready_at;
	t_heap			queue;
}	t_dongle;

/*
** t_coder: una persona (un hilo).
** - lock:         protege last_compile y compiles, que lee el monitor.
** - last_compile: instante (ms) en que EMPEZO su ultima compilacion
**                 (su deadline es last_compile + time_to_burnout).
** - first/second: sus dos dongles, en orden de indice (first < second).
**                 Sus mutex se bloquean SIEMPRE en ese orden: asi dos
**                 personas nunca se bloquean entre si.
*/
struct s_coder
{
	int				id;
	int				compiles;
	long			last_compile;
	t_state			state;
	pthread_t		thread;
	pthread_mutex_t	lock;
	t_dongle		*first;
	t_dongle		*second;
	t_sim			*sim;
};

/*
** t_sim: toda la simulacion (se pasa por puntero, sin globales).
** - print:  protege la salida Y el flag stopped. Asi "comprobar stopped e
**           imprimir" es una unica operacion y nada sale tras burned out.
**           Tambien protege la barrera de arranque (ready, start_cond).
** - ready:  barrera de arranque: ningun hilo empieza hasta que main los ha
**           creado todos y fija start. Asi todos arrancan a la vez.
** - *_init: cuantos mutex se llegaron a crear (para cleanup parcial).
** Orden de bloqueo: primero los mutex de dongle (si son dos, el de indice
** menor primero), luego print. coder->lock nunca se tiene a la vez que un
** mutex de dongle. Asi no hay ciclos entre mutex.
*/
struct s_sim
{
	int				n;
	long			t_burnout;
	long			t_compile;
	long			t_debug;
	long			t_refactor;
	int				must_compile;
	long			cooldown;
	int				edf;
	long			start;
	int				stopped;
	int				ready;
	t_dongle		*dongles;
	t_coder			*coders;
	pthread_t		monitor;
	pthread_mutex_t	print;
	pthread_cond_t	start_cond;
	int				print_ok;
	int				start_ok;
	int				d_init;
	int				c_init;
};

/* parse.c */
int			parse_args(t_sim *s, int argc, char **argv);

/* init.c */
int			init_sim(t_sim *s);
void		cleanup(t_sim *s);

/* heap.c */
void		heap_push(t_heap *h, t_req r);
void		heap_remove(t_heap *h, t_coder *c);

/* queue.c */
long		request_key(t_coder *c);
void		enqueue(t_coder *c, t_dongle *d, long key);
int			dongle_status(t_coder *c, t_dongle *d);

/* dongle.c */
int			acquire_dongles(t_coder *c);
void		release_dongle(t_sim *s, t_dongle *d);

/* routine.c */
void		wait_start(t_sim *s);
void		*coder_routine(void *arg);

/* monitor.c */
void		stop_sim(t_sim *s, t_coder *burned);
void		*monitor_routine(void *arg);

/* utils.c */
long		now_ms(t_sim *s);
void		ms_sleep_until(t_sim *s, long target);
void		ms_sleep(t_sim *s, long ms);
int			is_stopped(t_sim *s);
void		wake_all_dongles(t_sim *s);

/* log.c */
void		log_taken(t_coder *c);
void		change_state(t_coder *c, t_state state);

#endif
