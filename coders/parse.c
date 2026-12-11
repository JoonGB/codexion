/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:47:18 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:47:19 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** parse_num: convierte una cadena en un entero NO negativo. Rechaza la
** cadena vacia, cualquier caracter que no sea un digito (esto excluye
** signos y decimales) y los valores que no caben en un int.
*/
static int	parse_num(const char *str, long *out)
{
	long	value;
	int		i;

	if (str[0] == '\0')
		return (0);
	value = 0;
	i = 0;
	while (str[i] != '\0')
	{
		if (str[i] < '0' || str[i] > '9')
			return (0);
		value = value * 10 + (str[i] - '0');
		if (value > INT_MAX)
			return (0);
		i++;
	}
	*out = value;
	return (1);
}

/*
** parse_scheduler: acepta exactamente "fifo" o "edf" y lo guarda en s->edf.
*/
static int	parse_scheduler(t_sim *s, const char *str)
{
	if (strcmp(str, "fifo") == 0)
		s->edf = 0;
	else if (strcmp(str, "edf") == 0)
		s->edf = 1;
	else
		return (0);
	return (1);
}

/*
** parse_args: valida los 8 argumentos obligatorios (programa + 8) y rellena
** la simulacion. Devuelve 0 ante cualquier error (numero de argumentos,
** negativos, no enteros, scheduler desconocido, 0 personas).
*/
int	parse_args(t_sim *s, int argc, char **argv)
{
	long	v[7];
	int		i;

	if (argc != 9)
		return (0);
	i = -1;
	while (++i < 7)
	{
		if (!parse_num(argv[i + 1], &v[i]))
			return (0);
	}
	s->n = (int)v[0];
	s->t_burnout = v[1];
	s->t_compile = v[2];
	s->t_debug = v[3];
	s->t_refactor = v[4];
	s->must_compile = (int)v[5];
	s->cooldown = v[6];
	return (v[0] >= 1 && parse_scheduler(s, argv[8]));
}
