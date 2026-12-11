/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:46:51 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:46:53 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** wait_dongle: duerme en la condicion de UN dongle (con su mutex bloqueado).
** BUSY: espera un broadcast (alguien lo libera). COOLING: nadie senala el
** paso del tiempo, asi que usa pthread_cond_timedwait hasta el instante
** EXACTO en que acaba el cooldown. Antes de dormir comprueba stopped con el
** mutex del dongle tomado: asi no se pierde el despertar de la parada.
*/
static void	wait_dongle(t_coder *c, t_dongle *d, int status)
{
	struct timespec	ts;
	long			ready;

	if (is_stopped(c->sim))
		return ;
	if (status == BUSY)
	{
		pthread_cond_wait(&d->cond, &d->mutex);
		return ;
	}
	ready = c->sim->start + d->ready_at;
	ts.tv_sec = ready / 1000;
	ts.tv_nsec = (ready % 1000) * 1000000;
	pthread_cond_timedwait(&d->cond, &d->mutex, &ts);
}

/*
** grab: con los DOS mutex tomados, marca los dos dongles como ocupados,
** saca a la persona de sus dos colas y suelta los mutex. Los dos dongles se
** cogen en una unica operacion indivisible: nadie sostiene uno esperando el
** otro (se rompe hold and wait).
*/
static void	grab(t_coder *c)
{
	c->first->taken = 1;
	c->second->taken = 1;
	heap_remove(&c->first->queue, c);
	heap_remove(&c->second->queue, c);
	pthread_mutex_unlock(&c->second->mutex);
	pthread_mutex_unlock(&c->first->mutex);
}

/*
** try_take: un intento. Bloquea los mutex de sus dos dongles SIEMPRE en
** orden de indice (first, second): asi dos personas nunca se bloquean
** entre si. Si ambos estan disponibles, los coge. Si no, busca el primero que
** no lo este, suelta el otro mutex y duerme solo en el del dongle que
** bloquea (nunca se duerme con un segundo mutex tomado). Devuelve 1 si cogio.
*/
static int	try_take(t_coder *c)
{
	t_dongle	*x;
	t_dongle	*y;
	int			status;

	pthread_mutex_lock(&c->first->mutex);
	pthread_mutex_lock(&c->second->mutex);
	x = c->first;
	y = c->second;
	status = dongle_status(c, x);
	if (status == AVAILABLE)
	{
		x = c->second;
		y = c->first;
		status = dongle_status(c, x);
	}
	if (status == AVAILABLE)
	{
		grab(c);
		return (1);
	}
	pthread_mutex_unlock(&y->mutex);
	wait_dongle(c, x, status);
	pthread_mutex_unlock(&x->mutex);
	return (0);
}

/*
** acquire_dongles: se anuncia en las colas de sus DOS dongles (con la misma
** clave) y reintenta hasta coger los dos a la vez. Devuelve 1 con los dos
** dongles, o 0 si la simulacion termino mientras esperaba.
*/
int	acquire_dongles(t_coder *c)
{
	long	key;
	int		taken;

	key = request_key(c);
	enqueue(c, c->first, key);
	enqueue(c, c->second, key);
	taken = 0;
	while (!taken && !is_stopped(c->sim))
		taken = try_take(c);
	return (taken);
}

/*
** release_dongle: devuelve un dongle a la mesa. Empieza su cooldown
** (ready_at = ahora + dongle_cooldown) y despierta a los que lo esperan.
*/
void	release_dongle(t_sim *s, t_dongle *d)
{
	pthread_mutex_lock(&d->mutex);
	d->taken = 0;
	d->ready_at = now_ms(s) + s->cooldown;
	pthread_cond_broadcast(&d->cond);
	pthread_mutex_unlock(&d->mutex);
}
