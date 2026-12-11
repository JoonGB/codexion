/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:47:02 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:47:03 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** state_msg: texto que se imprime al entrar en cada estado (WAITING no se
** imprime: no existe en el formato del enunciado).
*/
static char	*state_msg(t_state state)
{
	if (state == COMPILING)
		return ("is compiling");
	if (state == DEBUGGING)
		return ("is debugging");
	return ("is refactoring");
}

/*
** put_line: imprime "timestamp id mensaje" si la simulacion sigue activa.
** Se llama con s->print bloqueado.
*/
static void	put_line(t_coder *c, char *msg)
{
	if (!c->sim->stopped)
		printf("%ld %d %s\n", now_ms(c->sim), c->id, msg);
}

/*
** log_taken: "has taken a dongle". Con el mutex de salida bloqueado nunca se
** mezclan dos mensajes y nada sale despues de un burned out.
*/
void	log_taken(t_coder *c)
{
	pthread_mutex_lock(&c->sim->print);
	put_line(c, "has taken a dongle");
	pthread_mutex_unlock(&c->sim->print);
}

/*
** change_state: UNICO PUNTO donde una persona cambia de estado: guarda el
** nuevo estado y lo imprime, bajo el mutex de salida.
*/
void	change_state(t_coder *c, t_state state)
{
	pthread_mutex_lock(&c->sim->print);
	c->state = state;
	if (state != WAITING)
		put_line(c, state_msg(state));
	pthread_mutex_unlock(&c->sim->print);
}
