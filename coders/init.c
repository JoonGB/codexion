/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:46:59 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:47:00 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** init_dongles: reserva los n dongles y crea el mutex y la condicion de
** cada uno. s->d_init cuenta cuantos se crearon por completo, para que
** cleanup() destruya solo esos si algo falla a medias.
*/
static int	init_dongles(t_sim *s)
{
	int	i;

	s->dongles = malloc(sizeof(t_dongle) * s->n);
	if (!s->dongles)
		return (0);
	memset(s->dongles, 0, sizeof(t_dongle) * s->n);
	i = -1;
	while (++i < s->n)
	{
		if (pthread_mutex_init(&s->dongles[i].mutex, NULL) != 0)
			return (0);
		if (pthread_cond_init(&s->dongles[i].cond, NULL) != 0)
		{
			pthread_mutex_destroy(&s->dongles[i].mutex);
			return (0);
		}
		s->d_init++;
	}
	return (1);
}

/*
** assign_dongles: la persona i+1 se sienta entre el dongle i (izquierdo) y
** el (i+1) % n (derecho). Guarda primero el de INDICE MENOR: todos piden
** sus dongles en ese orden, lo que impide la espera circular (la ultima
** persona pide primero el 0 y luego el n-1).
*/
static void	assign_dongles(t_sim *s, int i)
{
	int	left;
	int	right;

	left = i;
	right = (i + 1) % s->n;
	if (left < right)
	{
		s->coders[i].first = &s->dongles[left];
		s->coders[i].second = &s->dongles[right];
	}
	else
	{
		s->coders[i].first = &s->dongles[right];
		s->coders[i].second = &s->dongles[left];
	}
}

/*
** init_coders: reserva las n personas, las numera 1..n, les asigna sus
** dongles y crea el mutex de cada una.
*/
static int	init_coders(t_sim *s)
{
	int	i;

	s->coders = malloc(sizeof(t_coder) * s->n);
	if (!s->coders)
		return (0);
	memset(s->coders, 0, sizeof(t_coder) * s->n);
	i = -1;
	while (++i < s->n)
	{
		s->coders[i].id = i + 1;
		s->coders[i].sim = s;
		assign_dongles(s, i);
		if (pthread_mutex_init(&s->coders[i].lock, NULL) != 0)
			return (0);
		s->c_init++;
	}
	return (1);
}

/*
** init_sim: crea el mutex de salida, la condicion de arranque, los dongles
** y las personas.
** Devuelve 1 si todo se creo correctamente.
*/
int	init_sim(t_sim *s)
{
	if (pthread_mutex_init(&s->print, NULL) != 0)
		return (0);
	s->print_ok = 1;
	if (pthread_cond_init(&s->start_cond, NULL) != 0)
		return (0);
	s->start_ok = 1;
	return (init_dongles(s) && init_coders(s));
}

/*
** cleanup: destruye solo lo que se llego a crear y libera la memoria
** (free(NULL) es seguro, asi que sirve tras un fallo parcial).
*/
void	cleanup(t_sim *s)
{
	int	i;

	i = -1;
	while (++i < s->d_init)
	{
		pthread_mutex_destroy(&s->dongles[i].mutex);
		pthread_cond_destroy(&s->dongles[i].cond);
	}
	i = -1;
	while (++i < s->c_init)
		pthread_mutex_destroy(&s->coders[i].lock);
	if (s->start_ok)
		pthread_cond_destroy(&s->start_cond);
	if (s->print_ok)
		pthread_mutex_destroy(&s->print);
	free(s->dongles);
	free(s->coders);
}
