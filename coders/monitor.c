/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:47:16 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:47:17 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** stop_sim: detiene la simulacion. Con el mutex de salida bloqueado imprime
** "burned out" (si hay un agotado) y marca stopped en la misma operacion:
** nada puede imprimirse entre ambas cosas ni despues. Quien la llama debe
** despertar despues a los hilos dormidos (wake_all_dongles), ya sin locks.
*/
void	stop_sim(t_sim *s, t_coder *burned)
{
	pthread_mutex_lock(&s->print);
	if (burned && !s->stopped)
		printf("%ld %d burned out\n", now_ms(s), burned->id);
	s->stopped = 1;
	pthread_mutex_unlock(&s->print);
}

/*
** check_burnout: ¿alguien ha superado time_to_burnout sin empezar a
** compilar? Se decide con el lock de la persona bloqueado: si estuviera
** a punto de empezar a compilar, su actualizacion de last_compile esperaria
** a este lock, asi que nunca se declara un agotamiento falso.
*/
static int	check_burnout(t_sim *s)
{
	int		i;
	t_coder	*c;

	i = -1;
	while (++i < s->n)
	{
		c = &s->coders[i];
		pthread_mutex_lock(&c->lock);
		if (now_ms(s) - c->last_compile >= s->t_burnout)
		{
			stop_sim(s, c);
			pthread_mutex_unlock(&c->lock);
			return (1);
		}
		pthread_mutex_unlock(&c->lock);
	}
	return (0);
}

/*
** all_done: 1 si todas las personas han compilado al menos
** number_of_compiles_required veces.
*/
static int	all_done(t_sim *s)
{
	int	i;
	int	done;

	done = 1;
	i = -1;
	while (++i < s->n)
	{
		pthread_mutex_lock(&s->coders[i].lock);
		if (s->coders[i].compiles < s->must_compile)
			done = 0;
		pthread_mutex_unlock(&s->coders[i].lock);
	}
	return (done);
}

/*
** monitor_routine: hilo monitor. Revisa la mesa cada 0,5 ms, muy por debajo
** de los 10 ms que permite el subject para anunciar un agotamiento.
*/
void	*monitor_routine(void *arg)
{
	t_sim	*s;

	s = (t_sim *)arg;
	wait_start(s);
	while (!is_stopped(s))
	{
		if (check_burnout(s))
		{
			wake_all_dongles(s);
			return (NULL);
		}
		if (all_done(s))
		{
			stop_sim(s, NULL);
			wake_all_dongles(s);
			return (NULL);
		}
		usleep(500);
	}
	return (NULL);
}
