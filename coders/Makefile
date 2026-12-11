# **************************************************************************** #
#                                                                              #
#                                                          :::      ::::::::   #
#   Makefile                                             :+:      :+:    :+:   #
#                                                      +:+ +:+         +:+     #
#   By: jgarcia4 <jgarcia4@student.42barcelona.com>  +#+  +:+       +#+        #
#                                                  +#+#+#+#+#+   +#+           #
#   Created: 2026/12/11 14:47:11 by jgarcia4            #+#    #+#             #
#   Updated: 2026/12/11 14:47:13 by jgarcia4           ###   ########.fr       #
#                                                                              #
# **************************************************************************** #

# **************************************************************************** #
#  Makefile del proyecto codexion                                              #
#  Reglas obligatorias: $(NAME), all, clean, fclean, re                        #
#  Compilador cc con -Wall -Wextra -Werror -pthread. Sin relink: el binario    #
#  depende de los .o y solo se reenlaza si alguno cambia.                      #
# **************************************************************************** #

NAME	= codexion

CC		= cc
CFLAGS	= -Wall -Wextra -Werror -pthread

SRCS	= main.c parse.c init.c heap.c queue.c dongle.c routine.c monitor.c \
		  utils.c log.c
OBJS	= $(SRCS:.c=.o)

# Regla por defecto: construye el binario.
all: $(NAME)

# Enlaza el binario solo cuando algún objeto ha cambiado (evita el relink).
$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

# Compila cada fuente a objeto; cualquier cambio en el header recompila todo.
%.o: %.c codexion.h
	$(CC) $(CFLAGS) -c $< -o $@

# Elimina los archivos objeto.
clean:
	rm -f $(OBJS)

# Elimina los objetos y el binario.
fclean: clean
	rm -f $(NAME)

# Reconstruye desde cero.
re: fclean all

.PHONY: all clean fclean re
