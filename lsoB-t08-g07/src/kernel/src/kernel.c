/**
 * @file
 * @ingroup kernel_code
  * @author Erwin Meza <emezav@gmail.com>
 * @copyright GNU Public License. 
 * @brief Kernel con manejador de teclado (IRQ1) que muestra el carácter y su código ASCII.
 * Modificado por el grupo de laboratorio g07
 */

#include <asm.h>
#include <console.h>
#include <irq.h>
#include <kmem.h>
#include <paging.h>
#include <pci.h>
#include <pm.h>
#include <physmem.h>
#include <stdlib.h>
#include <string.h>

/* --------------------------------------------------------------------------
 * Variables globales para el estado del teclado
 * -------------------------------------------------------------------------- */
static int estado_shift = 0;
static int estado_ctrl = 0;

/* --------------------------------------------------------------------------
 * Mapas de teclado (basado en "HelpPC Reference" - teclado inglés)
 * -------------------------------------------------------------------------- */

// Mapa sin modificadores
static unsigned char mapa_normal[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n', 0,
    'a','s','d','f','g','h','j','k','l',';','\'','`',  0,'\\',
    'z','x','c','v','b','n','m',',','.','/',  0,'*',  0,' ',
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};

// Mapa con Shift presionado
static unsigned char mapa_shift[128] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+', '\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n', 0,
    'A','S','D','F','G','H','J','K','L',':','"','~',  0,'|',
    'Z','X','C','V','B','N','M','<','>','?',  0,'*',  0,' ',
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};

/* --------------------------------------------------------------------------
 * Manejador de interrupción de teclado (IRQ1)
 * -------------------------------------------------------------------------- */
void keyboard_handler(struct regs *r) {
    // Enviar EOI primero para evitar problemas
    outb(0x20, 0x20);
    
    // Verificar si hay datos disponibles
    unsigned char status = inb(0x64);
    if (!(status & 0x01))
        return;
    
    // Leer scan code
    unsigned char code = inb(0x60);
    int is_break = 0;
    
    // Detectar si es una tecla liberada (break code)
    if (code & 0x80) {
        is_break = 1;
        code &= 0x7F;
    }
    
    // Manejar teclas modificadoras
    // Shift (izquierdo: 0x2A, derecho: 0x36)
    if (code == 0x2A || code == 0x36) {
        estado_shift = !is_break;
        return;
    }
    
    // Ctrl (izquierdo: 0x1D)
    if (code == 0x1D) {
        estado_ctrl = !is_break;
        return;
    }
    
    // Solo procesar teclas presionadas (make codes)
    if (!is_break && code < 128) {
        unsigned char c = estado_shift ? mapa_shift[code] : mapa_normal[code];
        
        // Atajo: Ctrl + L → limpiar pantalla
        if (estado_ctrl && (c == 'l' || c == 'L')) {
            console_clear();
            console_printf("[Pantalla limpiada con Ctrl+L]\n");
            return;
        }
        
        // Imprimir carácter y su código ASCII
        if (c != 0) {
            console_printf("Tecla: '%c' | ASCII: %d (0x%X)\n", c, c, c);
        }
    }
}

/* --------------------------------------------------------------------------
 * Función principal del kernel
 * -------------------------------------------------------------------------- */
void cmain() {
    setup_console();
    setup_physical_memory();
    setup_interrupts();
    setup_paging();
    setup_kmem();
    setup_pci();

    install_irq_handler(1, keyboard_handler);

    console_printf("Kernel iniciado correctamente.\n");
    console_printf("Shift → mayúsculas | Ctrl+L → limpiar pantalla.\n");
    console_printf("Cada tecla mostrará su carácter y su código ASCII.\n\n");
}

