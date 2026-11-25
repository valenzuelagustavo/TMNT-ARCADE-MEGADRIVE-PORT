#ifndef HEAP_GUARD_H
#define HEAP_GUARD_H

// (24/11) Guardian del centinela del heap de SGDK.
//
// El heap termina en una palabra en 0 (MEMORY_HIGH - 2 = 0xFFF5FE) que marca el fin de la lista
// de bloques; justo encima empieza la pila (STACK_SIZE 0xA00 = 2,5 KB, crece hacia abajo). Si en
// ALGUN momento la pila pasa aunque sea 2 bytes del limite, esa palabra queda con basura aunque la
// pila despues vuelva a su lugar. Desde entonces MEM_pack/MEM_alloc recorren la lista "mas alla
// del final", toman palabras de la pila como tamanos de bloque y pueden entregar como libre un
// bloque que PISA LA PILA VIVA: el siguiente MEM_alloc (descompresion de tiles, VDP_loadTileSet,
// etc.) escribe sus 512 bytes sobre las direcciones de retorno -> "LINE 1010/1111 EMULATOR" o
// cuelgue. Es la firma de los reportes (buffer 0xFFF5CA-0xFFF7CA en todos). Aparece lejos de
// donde se produjo el pico, por eso salia justo en la fabrica despues del skate y no con el
// salto de nivel desde el menu (heap recien inicializado).
//
// Reescribir el 0 es barato e inocuo si se llama con la pila baja (escenas, bucles de nivel).
// Devuelve TRUE si la palabra estaba pisada (hubo un desborde de pila antes).
#include <genesis.h>

extern u16 heapGuardHits;           // cuantas veces se encontro pisada (para depurar)

static inline bool heapGuardFix(void) {
    vu16* end = (vu16*)(MEMORY_HIGH - 2);
    if (*end == 0) return FALSE;
    *end = 0;
    heapGuardHits++;
    return TRUE;
}

#endif
