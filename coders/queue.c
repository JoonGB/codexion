/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   queue.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:47:21 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:47:22 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** request_key: prioridad de la peticion (gana la menor). UNA sola clave para
** los dos dongles de la persona (si no, podrian quedar ordenadas al reves en
** cada cola y bloquearse entre si). fifo: el instante de la peticion.
** edf: el deadline, last_compile + time_to_burnout (solo el propio hilo
** escribe last_compile, asi que leerlo aqui no necesita el lock).
*/
long	request_key(t_coder *c)
{
	struct timeval	tv;

	if (c->sim->edf)
		return (c->last_compile + c->sim->t_burnout);
	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000000L + tv.tv_usec);
}

/*
** enqueue: pone la peticion de la persona en la cola de prioridad del dongle.
*/
void	enqueue(t_coder *c, t_dongle *d, long key)
{
	t_req	r;

	r.coder = c;
	r.key = key;
	pthread_mutex_lock(&d->mutex);
	heap_push(&d->queue, r);
	pthread_mutex_unlock(&d->mutex);
}

/*
** my_key: la clave con la que la persona esta en la cola del dongle.
** Se llama con d->mutex bloqueado y la persona ya encolada.
*/
static long	my_key(t_coder *c, t_dongle *d)
{
	int	i;

	i = 0;
	while (d->queue.arr[i].coder != c)
		i++;
	return (d->queue.arr[i].key);
}

/*
** dongle_status: ¿puede la persona usar este dongle ahora?
**  - BUSY:      esta en una mano, o hay en su cola una peticion ESTRICTAMENTE
**               mas prioritaria (clave menor; con claves iguales nadie bloquea
**               a nadie, asi con edf todos arrancan a la vez);
**  - COOLING:   libre y nadie delante, pero aun no acabo su cooldown;
**  - AVAILABLE: se puede coger.
** Se llama con d->mutex bloqueado.
*/
int	dongle_status(t_coder *c, t_dongle *d)
{
	if (d->taken || d->queue.arr[0].key < my_key(c, d))
		return (BUSY);
	if (now_ms(c->sim) < d->ready_at)
		return (COOLING);
	return (AVAILABLE);
}
