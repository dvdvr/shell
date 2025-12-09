#ifndef P2_H
#define P2_H

#include <stddef.h>
#include <sys/ipc.h>
#include <sys/types.h>

/* Estructuras para memoria compartida */
typedef struct NodoShared {
  key_t clave;
  void *direccion;
  size_t tam;
  struct NodoShared *sig;
} NodoShared;

typedef struct ListaShared {
  NodoShared *head;
} ListaShared;

/* ============ COMANDOS PRINCIPALES ============ */

/* Comando malloc: asigna/libera memoria con malloc */
void cmd_malloc(char *tr[]);

/* Comando shared: gestiona memoria compartida */
void cmd_shared(char *tr[]);

/* Comando mmap: mapea ficheros en memoria */
void cmd_mmap(char *tr[]);

/* Comando free: libera bloque por dirección */
void cmd_free(char *tr[]);

/* Comando memfill: rellena memoria con un byte */
void cmd_memfill(char *tr[]);

/* Comando memdump: vuelca contenido de memoria */
void cmd_memdump(char *tr[]);

/* Comando mem: muestra información de memoria */
void cmd_mem(char *tr[]);

/* Comando readfile: lee fichero a memoria */
void cmd_readfile(char *tr[]);

/* Comando writefile: escribe memoria a fichero */
void cmd_writefile(char *tr[]);

/* Comando read: lee de descriptor a memoria */
void cmd_read(char *tr[]);

/* Comando write: escribe memoria a descriptor */
void cmd_write(char *tr[]);

/* Comando recurse: función recursiva de prueba */
void cmd_recurse(char *tr[]);

/* ============ FUNCIONES AUXILIARES ============ */

/* Convierte cadena a puntero */
void *str_to_pointer(char *s);

/* Lee fichero completo a memoria */
ssize_t leer_fichero(char *f, void *p, size_t cont);

/* Obtiene memoria compartida por clave */
void *obtener_memoria_shmget(key_t clave, size_t tam);

/* Mapea fichero en memoria */
void *mapear_fichero(char *fichero, int protection);

/* Imprime lista de bloques de memoria compartida */
void imprimir_lista_shared(ListaShared *L);

/* Imprime lista de bloques mmap */
void imprimir_lista_mmap(void);

/* Imprime lista de bloques malloc */
void imprimir_lista_malloc(void);

/* Imprime lista unificada de bloques */
void imprimir_lista_bloques(void);

/* Ejecuta comando pmap/vmmap */
void do_pmap(void);

/* Inserta nodo en lista de memoria compartida */
void insertar_nodo_shared(ListaShared *Lptr, void *direccion, size_t tam,
                        key_t clave);

/* Obtiene dirección de bloque compartido por clave */
void *direccion_nodo_shared(ListaShared *Lptr, key_t clave);
/* Elimina nodo de lista compartida por dirección */
int eliminar_nodo_direccion(ListaShared *Lptr, void *direccion);

/* Inserta nodo en lista malloc */
void insertar_nodo_malloc(void *p, size_t tam);

#endif /* P2_H */