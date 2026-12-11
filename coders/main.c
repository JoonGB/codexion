/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:47:05 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:47:07 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** error_exit: imprime un mensaje de error por stderr y devuelve 1, que
** main() propaga como código de salida del programa. Centraliza el formato
** de todos los errores (argumentos inválidos, fallos de inicialización...).
*/
static int	error_exit(const char *msg)
{
	fprintf(stderr, "codexion: error: %s\n", msg);
	return (1);
}

/*
** start_sim: suelta la barrera de arranque. Fija el instante cero de la
** simulacion (s->start, que vale 0 hasta ahora, asi que now_ms devuelve la
** hora absoluta) y despierta a todos los hilos a la vez.
*/
static void	start_sim(t_sim *s)
{
	pthread_mutex_lock(&s->print);
	s->start = now_ms(s);
	s->ready = 1;
	pthread_cond_broadcast(&s->start_cond);
	pthread_mutex_unlock(&s->print);
}

/*
** run_sim: crea un hilo por persona y el hilo monitor (todos esperan en la
** barrera de arranque), suelta la barrera y espera (join) a que terminen.
** Si la creacion de cualquier hilo falla, detiene la simulacion, suelta la
** barrera para que los hilos ya creados puedan salir, los recoge y devuelve 0.
*/
static int	run_sim(t_sim *s)
{
	int	i;
	int	created;

	created = 0;
	while (created < s->n && pthread_create(&s->coders[created].thread,
			NULL, coder_routine, &s->coders[created]) == 0)
		created++;
	if (created == s->n
		&& pthread_create(&s->monitor, NULL, monitor_routine, s) == 0)
	{
		start_sim(s);
		pthread_join(s->monitor, NULL);
		i = -1;
		while (++i < s->n)
			pthread_join(s->coders[i].thread, NULL);
		return (1);
	}
	stop_sim(s, NULL);
	start_sim(s);
	wake_all_dongles(s);
	i = -1;
	while (++i < created)
		pthread_join(s->coders[i].thread, NULL);
	return (0);
}

/*
** main: valida y parsea los argumentos, inicializa la simulacion, la
** ejecuta y libera todo. Devuelve 0 en exito y 1 ante cualquier error.
*/
int	main(int argc, char **argv)
{
	t_sim	s;

	memset(&s, 0, sizeof(t_sim));
	if (!parse_args(&s, argc, argv))
		return (error_exit("argumentos invalidos. Uso: ./codexion "
				"number_of_coders time_to_burnout time_to_compile "
				"time_to_debug time_to_refactor number_of_compiles_required "
				"dongle_cooldown scheduler(fifo|edf)"));
	if (!init_sim(&s))
	{
		cleanup(&s);
		return (error_exit("fallo al inicializar recursos"));
	}
	if (!run_sim(&s))
	{
		cleanup(&s);
		return (error_exit("fallo al crear los hilos"));
	}
	cleanup(&s);
	return (0);
}
