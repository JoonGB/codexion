/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:47:30 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:47:31 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** now_ms: milisegundos transcurridos desde el inicio de la simulacion
** (gettimeofday). s->start no cambia tras el arranque, no necesita mutex.
** Con s->start == 0 devuelve la hora absoluta (asi se fija s->start).
*/
long	now_ms(t_sim *s)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000L + tv.tv_usec / 1000 - s->start);
}

/*
** ms_sleep_until: duerme hasta un instante de la simulacion en pasos de
** 0,2 ms, comprobando la parada: es preciso y reacciona al instante cuando
** el monitor detiene la simulacion.
*/
void	ms_sleep_until(t_sim *s, long target)
{
	while (!is_stopped(s) && now_ms(s) < target)
		usleep(200);
}

/*
** ms_sleep: duerme una duracion en ms (depurar y refactorizar).
*/
void	ms_sleep(t_sim *s, long ms)
{
	ms_sleep_until(s, now_ms(s) + ms);
}

/*
** is_stopped: lee stopped de forma segura (bajo el mutex de salida).
*/
int	is_stopped(t_sim *s)
{
	int	value;

	pthread_mutex_lock(&s->print);
	value = s->stopped;
	pthread_mutex_unlock(&s->print);
	return (value);
}

/*
** wake_all_dongles: despierta a todos los que esperan algun dongle. Tomar el
** mutex de cada dongle antes del broadcast evita despertares perdidos: quien
** va a dormirse tiene ese mutex hasta que pthread_cond_wait lo suelta.
*/
void	wake_all_dongles(t_sim *s)
{
	int	i;

	i = -1;
	while (++i < s->n)
	{
		pthread_mutex_lock(&s->dongles[i].mutex);
		pthread_cond_broadcast(&s->dongles[i].cond);
		pthread_mutex_unlock(&s->dongles[i].mutex);
	}
}
