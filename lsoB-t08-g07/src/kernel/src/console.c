/**
 * @file
 * @ingroup kernel_code 
 * @author Erwin Meza <emezav@gmail.com>
 * @copyright GNU Public License. 
 *
 * @brief Contiene las primitivas basicas para entrada / salida
 */

#include <pm.h>
#include <asm.h>
#include <stdlib.h>
#include <console.h>
#include <string.h>

/** @brief Apuntador al inicio de la memoria de video. */
unsigned short * videoptr = 
        (unsigned short *) (VIDEO_START_ADDR);

/** @brief Byte que almacena los atributos de texto */
char text_attributes = COLOR(LIGHTGRAY, BLACK);

/** @brief Variable que controla el número de líneas de la pantalla */
int screen_lines = SCREEN_LINES;

/** @brief Variable que controla el número de columnas de la pantalla */
int screen_columns = SCREEN_COLUMNS;

/** @brief Variable que controla la línea actual en la pantalla */
int current_line = 0;

/** @brief Variable que controla la columna actual en la pantalla */
int current_column = 0;

void console_scroll(void);
void console_update_cursor(void);

/**
 * @brief Inicializar la consola
*/
void setup_console(void) {
    console_clear();
}

/**
 * @brief Imprime un caracter en la memoria de video.
 */
void console_putchar(char c) {

	int is_printable;

	unsigned int offset;
	unsigned short * tmp;
	char linea[80];

	/* El caracter es imprimible? */
	if (c >= ' ') {
		is_printable = 1;
	}else {
		is_printable = 0;
	}

	if (c == BACKSPACE) {
		if (current_column != 0) {
			current_column--;
		}else {
			if (current_line > 0) {
				current_column = SCREEN_COLUMNS;
				current_line--;
			}
		}
	}else if (c == TAB) {
		current_column = (current_column + TABSIZE) & ~(TABSIZE-1);
	}else if (c == LF) {
		current_column = 0;
		current_line++;
	}else if(c == CR) {
		current_column = 0;
	}

	if (is_printable) {
		if (current_column == SCREEN_COLUMNS) {
			current_column = 0;
			current_line ++;
			if (current_line == SCREEN_LINES) {
				console_scroll();
			}
		}
        videoptr = (unsigned short *)VIDEO_START_ADDR + 
            ((current_line * SCREEN_COLUMNS) + current_column);
		current_column++;
		*videoptr = (text_attributes << 8 | c);
	 }
	console_update_cursor();
}

/**
 * @brief Alias de compatibilidad (soluciona error de símbolo no definido)
 * Permite usar console_putc() como sinónimo de console_putchar().
 */
void console_putc(char c) {
    console_putchar(c);
}

/**
 * @brief Imprime una cadena de caracteres en la memoria de video.
 */
void console_puts(char * s ) {

	char * aux;
	char c;
	int is_printable;
	unsigned int offset;

	aux = s;

	if (aux == 0) {return;}

	while ((c = *aux++) != '\0'){
        console_putchar(c);
	}
}

/**
 * @brief Función para limpiar la pantalla
*/
void console_clear(void) {
	char linea[SCREEN_COLUMNS];
	int i;
	for (i = 0; i < SCREEN_COLUMNS; i++) {
		linea[i] = SPACE;
	}

	videoptr = (unsigned short *) VIDEO_START_ADDR;
	for (i = 0; i < SCREEN_LINES; i++) {
		console_puts(linea);
	}
	videoptr = (unsigned short *) VIDEO_START_ADDR;
	current_line = 0;
	current_column = 0;
	console_update_cursor();
}

void console_update_cursor(void) {

	int line;
	int column;

	unsigned int tmp;

	if (current_line >= SCREEN_LINES) {
		console_scroll();
	}

	line = current_line;
	column = current_column;

	tmp = (line * SCREEN_COLUMNS) + column;

	outb(0x3D4, 0x0F);
	outb(0x3D5, tmp);
	outb(0x3D4, 0x0E);
	outb(0x3D5, tmp >> 8);
}

void console_scroll(void) {
	int i;
	unsigned short * tmp_video;
	tmp_video = (unsigned short *)VIDEO_START_ADDR + (SCREEN_COLUMNS);
	for (i=0; i<(SCREEN_LINES - 1) * SCREEN_COLUMNS; i++) {
			*(tmp_video-SCREEN_COLUMNS) = *tmp_video;
			tmp_video++;
	}
	tmp_video = (unsigned short *)VIDEO_START_ADDR + ((SCREEN_LINES - 1) *
					SCREEN_COLUMNS);
	for (i=0; i< SCREEN_COLUMNS; i++) {
			*(tmp_video) = (text_attributes << 8 | SPACE);
			tmp_video++;
	}
	videoptr = (unsigned short *)VIDEO_START_ADDR + ((SCREEN_LINES - 1) *
						SCREEN_COLUMNS);
	current_line = SCREEN_LINES - 1;
	current_column = 0;
}

void console_printf(char * format,...) {
        char ** arg;
        char c;
        char buf[255];
        char *p;
        int i;

        arg = (char **)&format;
        arg++;

        while ((c = *format++) != '\0') {
                if (c != '%') {
                        console_putchar(c);
                        continue;
                }
                c = *format++;
                if (c == 'd') {
                    itoa (*((int *) arg++), buf, 10);
                    console_puts(buf);
                }else if (c == 'u') {
                    utoa (*((int *) arg++), buf, 10);
                    console_puts(buf);
                }else if(c == 'x') {
                        itoa (*((int *) arg++), buf, 16);
                        console_puts(buf);
                }else if(c == 'b') {
                        itoa (*((int *) arg++), buf, 2);
                        console_puts(buf);
                }else if(c == 'o') {
                    itoa (*((int *) arg++), buf, 8);
                    console_puts(buf);
                } else if(c == 's') {
                        p = *arg++;
                        if (p == 0 || *p == '\0') {
                                console_puts("(null)");
                        }else {
                                console_puts(p);
                        }
                }else {
                        console_putchar( *((int *) arg++));
                }
        }
}

void console_putxy(char * s, short x, short y) {

    int len;
    unsigned int offset;
    unsigned short * ptr;

    offset = (y * SCREEN_COLUMNS) + x;
    len = strlen(s);

    if (offset + len > SCREEN_COLUMNS * SCREEN_LINES) {
        return;
    }

	ptr = (unsigned short *) VIDEO_START_ADDR;
    ptr += offset;

    while (*s != 0) {
        if (*s >= 0x20 && *s < 0x7F) {
            *(ptr++) = (text_attributes << 8 | *s);
        }
        s++;
    }
}

