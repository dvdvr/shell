#ifndef P2_H
#define P2_H

#include <sys/types.h>
#include <sys/ipc.h>
#include <stddef.h>

/* shared list node and list */
typedef struct NodoShared {
    key_t clave;
    void *direccion;
    size_t tam;
    struct NodoShared *sig;
} NodoShared;

typedef struct ListaShared {
    NodoShared *head;
} ListaShared;

/* shell command entry points implemented in p2.c */
void cmd_malloc(char *tr[]);
void cmd_mmap(char *tr[]);
void cmd_shared(char *tr[]);
void cmd_mem(char *tr[]);
void cmd_memfill(char *tr[]);
void cmd_memdump(char *tr[]);
void cmd_free(char *tr[]);
void cmd_readfile(char *tr[]);
void cmd_writefile(char *tr[]);
void cmd_read(char *tr[]);
void cmd_write(char *tr[]);
void cmd_recurse(char *tr[]);

/* utility functions exported (used across files) */
void *CadenatoPointer(char *s);
ssize_t leer_fichero(char *f, void *p, size_t cont);
void *ObtenerMemoriaShmget(key_t clave, size_t tam);
void *MapearFichero(char *fichero, int protection);
void ImprimirListaShared(ListaShared *L);
void ImprimirListaMmap(void);
void ImprimirListaMalloc(void);
void ImprimirListaBloques(void);
void Do_pmap(void);

/* shared-list helpers (now declared so no implicit declarations) */
void InsertarNodoShared(ListaShared *Lptr, void *direccion, size_t tam, key_t clave);
void *DireccionNodoShared(ListaShared *Lptr, key_t clave);
int EliminarNodoDireccion(ListaShared *Lptr, void *direccion);

#endif /* P2_H */