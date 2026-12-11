/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jgarcia4 <jgarcia4@student.42barcelona.com>+#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 14:46:55 by jgarcia4          #+#    #+#             */
/*   Updated: 2026/12/11 14:46:56 by jgarcia4         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** swap_req: intercambia dos peticiones del heap.
*/
static void	swap_req(t_req *a, t_req *b)
{
	t_req	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

/*
** sift_up: sube la peticion i mientras su clave sea menor que la de su
** padre. Con claves iguales no hay intercambio: a igualdad, quien llego antes.
*/
static void	sift_up(t_heap *h, int i)
{
	int	parent;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (h->arr[parent].key <= h->arr[i].key)
			break ;
		swap_req(&h->arr[parent], &h->arr[i]);
		i = parent;
	}
}

/*
** sift_down: baja la peticion i intercambiandola siempre con su hijo de
** menor clave, mientras ese hijo tenga una clave menor que la suya.
*/
static void	sift_down(t_heap *h, int i)
{
	int	child;

	while (2 * i + 1 < h->size)
	{
		child = 2 * i + 1;
		if (child + 1 < h->size && h->arr[child + 1].key < h->arr[child].key)
			child++;
		if (h->arr[i].key <= h->arr[child].key)
			break ;
		swap_req(&h->arr[i], &h->arr[child]);
		i = child;
	}
}

/*
** heap_push: inserta una peticion al final y la sube (sift-up). O(log n).
** La peticion mas prioritaria (clave minima) queda siempre en arr[0].
*/
void	heap_push(t_heap *h, t_req r)
{
	h->arr[h->size] = r;
	h->size++;
	sift_up(h, h->size - 1);
}

/*
** heap_remove: quita del heap la peticion de una persona (este o no en la
** raiz): pone el ultimo elemento en su hueco y lo recoloca subiendo o
** bajando segun haga falta. O(log n). La persona debe estar en el heap.
*/
void	heap_remove(t_heap *h, t_coder *c)
{
	int	i;

	i = 0;
	while (h->arr[i].coder != c)
		i++;
	h->size--;
	if (i == h->size)
		return ;
	h->arr[i] = h->arr[h->size];
	sift_up(h, i);
	sift_down(h, i);
}
