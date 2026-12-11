/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   routine.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:47:25 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:47:26 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** wait_start: barrera de arranque. Duerme hasta que main fija start y pone
** ready, una vez creados TODOS los hilos: asi nadie arranca antes que otro
** y el reloj de burnout de todos empieza a la vez. El while protege de
** despertares espurios.
*/
void	wait_start(t_sim *s)
{
	pthread_mutex_lock(&s->print);
	while (!s->ready)
		pthread_cond_wait(&s->start_cond, &s->print);
	pthread_mutex_unlock(&s->print);
}

/*
** one_cycle: un ciclo completo. Al tener los dos dongles empieza a compilar:
** fija last_compile (renueva el deadline). Compila hasta start + time_to_compile
** (instante exacto, sin acumular deriva). Al acabar anota la compilacion,
** pasa a DEBUGGING y DESPUES devuelve los dongles: asi el log siempre
** muestra el fin de una compilacion antes de que un vecino use sus dongles.
*/
static void	one_cycle(t_coder *c)
{
	t_sim	*s;
	long	start;

	s = c->sim;
	change_state(c, WAITING);
	if (!acquire_dongles(c))
		return ;
	log_taken(c);
	log_taken(c);
	start = now_ms(s);
	pthread_mutex_lock(&c->lock);
	c->last_compile = start;
	pthread_mutex_unlock(&c->lock);
	change_state(c, COMPILING);
	ms_sleep_until(s, start + s->t_compile);
	pthread_mutex_lock(&c->lock);
	c->compiles++;
	pthread_mutex_unlock(&c->lock);
	change_state(c, DEBUGGING);
	release_dongle(s, c->first);
	release_dongle(s, c->second);
	ms_sleep(s, s->t_debug);
	change_state(c, REFACTORING);
	ms_sleep(s, s->t_refactor);
}

/*
** lone_coder: caso de una sola persona. Solo hay un dongle y compilar
** necesita dos: lo toma y espera a que el monitor la declare agotada.
*/
static void	lone_coder(t_coder *c)
{
	pthread_mutex_lock(&c->first->mutex);
	c->first->taken = 1;
	pthread_mutex_unlock(&c->first->mutex);
	log_taken(c);
	ms_sleep_until(c->sim, LONG_MAX);
}

/*
** coder_routine: funcion de cada hilo-persona. Espera la barrera de arranque
** y repite ciclos hasta que la simulacion se detiene. Con 2 o mas personas
** los ids IMPARES esperan 1 ms: los pares nunca son vecinos, asi que cogen
** sus dos dongles a la vez sin competir. Si todos pidieran en el mismo
** instante, con fifo la peticion mas antigua de cada par bloquearia a su
** vecino aunque aun no pudiera avanzar, y compilarian de uno en uno.
*/
void	*coder_routine(void *arg)
{
	t_coder	*c;

	c = (t_coder *)arg;
	wait_start(c->sim);
	if (c->sim->n == 1)
		lone_coder(c);
	else
	{
		if (c->id % 2 == 1)
			usleep(1000);
		while (!is_stopped(c->sim))
			one_cycle(c);
	}
	return (NULL);
}
