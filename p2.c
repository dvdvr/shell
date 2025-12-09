#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "p0.h"
#include "p1.h"
#include "p2.h"

#define TAM 1024

/* Variables globales para mem -vars */
int global_ext;
int global_ext_init = 42;
static int static_uninit;
static int static_init = 7;

/* Listas de bloques de memoria */
static ListaShared L = {.head = NULL};

typedef enum { MB_MALLOC = 1, MB_SHARED = 2, MB_MMAP = 3 } memblock_type_t;

typedef struct MemBlock {
  void *addr;
  size_t size;
  time_t atime;
  memblock_type_t type;
  key_t key;
  char *name;
  int fd;
  struct MemBlock *next;
} MemBlock;

static MemBlock *block_list = NULL;

typedef struct MallocNode {
  void *addr;
  size_t size;
  struct MallocNode *next;
} MallocNode;

static MallocNode *malloc_list = NULL;

typedef struct MmapNode {
  void *addr;
  size_t size;
  int fd;
  char *name;
  struct MmapNode *next;
} MmapNode;

static MmapNode *mmap_list = NULL;

/* ============ FUNCIONES AUXILIARES DE LISTAS ============ */

static MemBlock *buscar_bloque_addr(void *addr) {
  MemBlock *b = block_list;
  while (b) {
    if (b->addr == addr)
      return b;
    b = b->next;
  }
  return NULL;
}

static void insertar_bloque(void *addr, size_t size, memblock_type_t type,
                           key_t key, const char *name, int fd) {
  MemBlock *n = malloc(sizeof(MemBlock));
  if (!n) {
    perror("malloc (insertar_bloque)");
    return;
  }
  n->addr = addr;
  n->size = size;
  time(&n->atime);
  n->type = type;
  n->key = key;
  n->fd = fd;
  n->name = name ? strdup(name) : NULL;
  n->next = block_list;
  block_list = n;
}

static int eliminar_bloque_addr(void *addr) {
  MemBlock *prev = NULL, *cur = block_list;
  while (cur) {
    if (cur->addr == addr) {
      if (prev)
        prev->next = cur->next;
      else
        block_list = cur->next;
      free(cur->name);
      free(cur);
      return 1;
    }
    prev = cur;
    cur = cur->next;
  }
  return 0;
}

static int eliminar_bloque_key(key_t key) {
  MemBlock *prev = NULL, *cur = block_list;
  while (cur) {
    if (cur->type == MB_SHARED && cur->key == key) {
      if (prev)
        prev->next = cur->next;
      else
        block_list = cur->next;
      free(cur->name);
      free(cur);
      return 1;
    }
    prev = cur;
    cur = cur->next;
  }
  return 0;
}

void imprimir_lista_bloques(void) {
  MemBlock *aux = block_list;
  char buf[64];
  if (!aux) {
    printf("No hay bloques gestionados.\n");
    return;
  }
  printf("Bloques gestionados:\n");
  printf("%-16s %-10s %-8s %-10s %-20s %s\n", "Addr", "Size", "Type", "Key/Fd",
         "Time", "Name");
  while (aux) {
    struct tm tm;
    localtime_r(&aux->atime, &tm);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    const char *type_s = (aux->type == MB_MALLOC)   ? "malloc"
                         : (aux->type == MB_SHARED) ? "shared"
                                                    : "mmap";
    if (aux->type == MB_SHARED)
      printf("%-16p %-10lu %-8s %-10lu %-20s %s\n", aux->addr,
             (unsigned long)aux->size, type_s, (unsigned long)aux->key, buf,
             aux->name ? aux->name : "");
    else if (aux->type == MB_MMAP)
      printf("%-16p %-10lu %-8s %-10d %-20s %s\n", aux->addr,
             (unsigned long)aux->size, type_s, aux->fd, buf,
             aux->name ? aux->name : "");
    else
      printf("%-16p %-10lu %-8s %-10s %-20s %s\n", aux->addr,
             (unsigned long)aux->size, type_s, "-", buf,
             aux->name ? aux->name : "");
    aux = aux->next;
  }
}

/* ============ MALLOC ============ */

void insertar_nodo_malloc(void *p, size_t tam) {
  MallocNode *n = malloc(sizeof(MallocNode));
  if (!n) {
    perror("malloc (insertar_nodo_malloc)");
    return;
  }
  n->addr = p;
  n->size = tam;
  n->next = malloc_list;
  malloc_list = n;

  insertar_bloque(p, tam, MB_MALLOC, 0, NULL, -1);
}

void imprimir_lista_malloc() {
  MallocNode *aux = malloc_list;
  if (!aux) {
    printf("No hay bloques malloc asignados.\n");
    return;
  }
  printf("Bloques malloc asignados:\n");
  printf("%-16s %s\n", "Dirección", "Tamaño");
  while (aux) {
    printf("%-16p %lu\n", aux->addr, (unsigned long)aux->size);
    aux = aux->next;
  }
}

static void *eliminar_nodo_malloc_tam(size_t tam) {
  MallocNode *prev = NULL;
  MallocNode *cur = malloc_list;

  while (cur) {
    if (cur->size == tam) {
      void *addr = cur->addr;
      if (prev)
        prev->next = cur->next;
      else
        malloc_list = cur->next;
      free(cur);
      eliminar_bloque_addr(addr);
      return addr;
    }
    prev = cur;
    cur = cur->next;
  }
  return NULL;
}

static int eliminar_nodo_malloc_addr(void *addr) {
  MallocNode *prev = NULL;
  MallocNode *cur = malloc_list;

  while (cur) {
    if (cur->addr == addr) {
      if (prev)
        prev->next = cur->next;
      else
        malloc_list = cur->next;
      free(cur);
      eliminar_bloque_addr(addr);
      free(addr);
      return 1;
    }
    prev = cur;
    cur = cur->next;
  }
  return 0;
}

void cmd_malloc(char *tr[]) {
  if (tr == NULL || tr[1] == NULL) {
    imprimir_lista_malloc();
    return;
  }

  if (strcmp(tr[1], "-free") == 0) {
    if (tr[2] == NULL) {
      fprintf(stderr, "Uso: malloc -free <nbytes>\n");
      return;
    }
    char *end;
    size_t n = (size_t)strtoul(tr[2], &end, 10);
    if (end == tr[2] || n == 0) {
      fprintf(stderr, "Tamaño inválido: %s\n", tr[2]);
      return;
    }
    void *addr = eliminar_nodo_malloc_tam(n);
    if (addr == NULL) {
      printf("No hay bloques malloc de %lu bytes para liberar.\n",
             (unsigned long)n);
    } else {
      printf("Liberado bloque de %lu bytes en %p\n", (unsigned long)n, addr);
      free(addr);
    }
    return;
  }

  char *end;
  size_t n = (size_t)strtoul(tr[1], &end, 10);
  if (end == tr[1]) {
    fprintf(stderr, "Uso: malloc <nbytes>  o  malloc -free <nbytes>\n");
    return;
  }
  if (n == 0) {
    fprintf(stderr, "No se asignan bloques de 0 bytes\n");
    return;
  }

  void *p = malloc(n);
  if (!p) {
    perror("malloc");
    return;
  }

  memset(p, 0, n);
  insertar_nodo_malloc(p, n);
  printf("Asignados %lu bytes en %p\n", (unsigned long)n, p);
}

/* ============ SHARED MEMORY ============ */

void insertar_nodo_shared(ListaShared *Lptr, void *direccion, size_t tam,
                        key_t clave) {
  NodoShared *n = malloc(sizeof(NodoShared));
  if (!n)
    return;
  n->clave = clave;
  n->direccion = direccion;
  n->tam = tam;
  n->sig = Lptr->head;
  Lptr->head = n;

  insertar_bloque(direccion, tam, MB_SHARED, clave, NULL, -1);
}

void *direccion_nodo_shared(ListaShared *Lptr, key_t clave) {
  NodoShared *cur = Lptr->head;
  while (cur) {
    if (cur->clave == clave)
      return cur->direccion;
    cur = cur->sig;
  }
  return NULL;
}

void imprimir_lista_shared(ListaShared *Lptr) {
  NodoShared *aux = Lptr->head;
  if (!aux) {
    printf("No hay bloques de memoria compartida asignados.\n");
    return;
  }
  printf("Bloques de memoria compartida:\n");
  printf("%-10s %-16s %s\n", "Clave", "Dirección", "Tamaño");
  while (aux) {
    printf("%-10lu %-16p %lu\n", (unsigned long)aux->clave, aux->direccion,
           (unsigned long)aux->tam);
    aux = aux->sig;
  }
}

int eliminar_nodo_direccion(ListaShared *Lptr, void *direccion) {
  NodoShared *prev = NULL;
  NodoShared *cur = Lptr->head;
  while (cur) {
    if (cur->direccion == direccion) {
      if (prev)
        prev->sig = cur->sig;
      else
        Lptr->head = cur->sig;
      free(cur);
      return 0;
    }
    prev = cur;
    cur = cur->sig;
  }
  return -1;
}

void *obtener_memoria_shmget(key_t clave, size_t tam) {
  int id;
  if (tam > 0) {
    id = shmget(clave, tam, IPC_CREAT | 0666);
  } else {
    id = shmget(clave, 0, 0666);
  }
  if (id == -1)
    return NULL;
  void *p = shmat(id, NULL, 0);
  if (p == (void *)-1)
    return NULL;
  return p;
}

static void do_shared_create(char *tr[]) {
  key_t cl;
  size_t tam;
  void *p;

  if (tr[0] == NULL || tr[1] == NULL) {
    imprimir_lista_shared(&L);
    return;
  }

  cl = (key_t)strtoul(tr[0], NULL, 10);
  tam = (size_t)strtoul(tr[1], NULL, 10);
  if (tam == 0) {
    printf("No se asignan bloques de 0 bytes\n");
    return;
  }
  p = obtener_memoria_shmget(cl, tam);
  if (p != NULL) {
    int id = shmget(cl, 0, 0666);
    struct shmid_ds ds;
    size_t realtam = tam;
    if (id != -1 && shmctl(id, IPC_STAT, &ds) != -1)
      realtam = (size_t)ds.shm_segsz;
    insertar_nodo_shared(&L, p, realtam, cl);
    printf("Memoria compartida de clave %lu asignada en %p\n",
           (unsigned long)cl, p);
  } else {
    printf("Imposible asignar memoria compartida clave %lu: %s\n",
           (unsigned long)cl, strerror(errno));
  }
}

static void do_shared(char *tr[]) {
  key_t cl;
  void *p;

  if (tr[0] == NULL) {
    imprimir_lista_shared(&L);
    return;
  }

  cl = (key_t)strtoul(tr[0], NULL, 10);
  p = obtener_memoria_shmget(cl, 0);
  if (p != NULL) {
    int id = shmget(cl, 0, 0666);
    struct shmid_ds ds;
    size_t tam = 0;
    if (id != -1 && shmctl(id, IPC_STAT, &ds) != -1)
      tam = (size_t)ds.shm_segsz;
    insertar_nodo_shared(&L, p, tam, cl);
    printf("Memoria compartida de clave %lu adjuntada en %p\n",
           (unsigned long)cl, p);
  } else {
    printf("Imposible adjuntar memoria compartida clave %lu: %s\n",
           (unsigned long)cl, strerror(errno));
  }
}

static void do_shared_free(key_t cl) {
  void *p;
  if ((p = direccion_nodo_shared(&L, cl)) == NULL) {
    printf("No hay bloque de esa clave mapeado en el proceso\n");
    return;
  }
  if (shmdt(p) == -1) {
    perror("shmdt");
    return;
  }
  if (eliminar_nodo_direccion(&L, p) == -1) {
    printf("Imposible quitar de lista: %s\n", strerror(errno));
  } else {
    eliminar_bloque_key(cl);
    printf("Memoria compartida de clave %lu desasignada\n", (unsigned long)cl);
  }
}

static void do_shared_delkey(char *tr[]) {
  key_t clave;
  int id;
  char *key = tr[0];

  if (key == NULL || (clave = (key_t)strtoul(key, NULL, 10)) == IPC_PRIVATE) {
    printf("delkey necesita clave_valida\n");
    return;
  }
  if ((id = shmget(clave, 0, 0666)) == -1) {
    perror("shmget: imposible obtener memoria compartida");
    return;
  }
  if (shmctl(id, IPC_RMID, NULL) == -1)
    perror("shmctl: imposible eliminar memoria compartida");
  else
    printf("Clave %lu eliminada del sistema\n", (unsigned long)clave);
}

void cmd_shared(char *tr[]) {
  if (tr == NULL || tr[1] == NULL) {
    imprimir_lista_shared(&L);
    return;
  }

  if (strcmp(tr[1], "-create") == 0) {
    do_shared_create(&tr[2]);
    return;
  }

  if (strcmp(tr[1], "-free") == 0) {
    if (tr[2] == NULL) {
      fprintf(stderr, "Uso: shared -free <clave>\n");
      return;
    }
    key_t cl = (key_t)strtoul(tr[2], NULL, 10);
    do_shared_free(cl);
    return;
  }

  if (strcmp(tr[1], "-delkey") == 0) {
    do_shared_delkey(&tr[2]);
    return;
  }

  do_shared(&tr[1]);
}

/* ============ MMAP ============ */

void imprimir_lista_mmap(void) {
  MmapNode *aux = mmap_list;
  if (!aux) {
    printf("No hay bloques mmap asignados.\n");
    return;
  }
  printf("Bloques mmap asignados:\n");
  printf("%-16s %-10s %-4s %s\n", "Dirección", "Tamaño", "FD", "Fichero");
  while (aux) {
    printf("%-16p %-10lu %-4d %s\n", aux->addr, (unsigned long)aux->size,
           aux->fd, aux->name ? aux->name : "(null)");
    aux = aux->next;
  }
}

static void insertar_nodo_mmap(void *p, size_t tam, int df, const char *name) {
  MmapNode *n = malloc(sizeof(MmapNode));
  if (!n) {
    perror("malloc (insertar_nodo_mmap)");
    return;
  }
  n->addr = p;
  n->size = tam;
  n->fd = df;
  n->name = name ? strdup(name) : NULL;
  n->next = mmap_list;
  mmap_list = n;

  insertar_bloque(p, tam, MB_MMAP, 0, name, df);
}

static int eliminar_nodo_mmap_nombre(const char *name) {
  MmapNode *prev = NULL;
  MmapNode *cur = mmap_list;

  while (cur) {
    if (cur->name && strcmp(cur->name, name) == 0) {
      void *addr = cur->addr;
      size_t tam = cur->size;
      if (prev)
        prev->next = cur->next;
      else
        mmap_list = cur->next;
      if (munmap(addr, tam) == -1)
        perror("munmap");
      free(cur->name);
      free(cur);
      eliminar_bloque_addr(addr);
      return 1;
    }
    prev = cur;
    cur = cur->next;
  }
  return 0;
}

static int eliminar_nodo_mmap_addr(void *addr) {
  MmapNode *prev = NULL;
  MmapNode *cur = mmap_list;

  while (cur) {
    if (cur->addr == addr) {
      size_t tam = cur->size;
      if (prev)
        prev->next = cur->next;
      else
        mmap_list = cur->next;
      if (munmap(addr, tam) == -1)
        perror("munmap");
      free(cur->name);
      free(cur);
      eliminar_bloque_addr(addr);
      return 1;
    }
    prev = cur;
    cur = cur->next;
  }
  return 0;
}

void *mapear_fichero(char *fichero, int protection) {
  int df, map = MAP_PRIVATE, modo = O_RDONLY;
  struct stat s;
  void *p;

  if (protection & PROT_WRITE)
    modo = O_RDWR;
  if (stat(fichero, &s) == -1 || (df = open(fichero, modo)) == -1)
    return NULL;
  if ((p = mmap(NULL, s.st_size, protection, map, df, 0)) == MAP_FAILED) {
    close(df);
    return NULL;
  }
  insertar_nodo_mmap(p, s.st_size, -1, fichero);
  close(df);
  return p;
}

void cmd_mmap(char *tr[]) {
  if (tr == NULL || tr[1] == NULL) {
    imprimir_lista_mmap();
    return;
  }

  if (strcmp(tr[1], "-free") == 0) {
    if (tr[2] == NULL) {
      fprintf(stderr, "Uso: mmap -free <fichero>\n");
      return;
    }
    if (eliminar_nodo_mmap_nombre(tr[2])) {
      printf("Fichero %s desmapeado\n", tr[2]);
    } else {
      printf("No hay mapping de %s\n", tr[2]);
    }
    return;
  }

  char *perm = tr[2];
  int protection = 0;
  if (perm == NULL || strlen(perm) == 0) {
    fprintf(stderr, "Uso: mmap <fichero> <permisos>\n");
    fprintf(stderr, "Permisos en formato octal de 1 dígito (ej: 7, 6, 4)\n");
    fprintf(stderr, "O en formato rwx para replicar en los 3 niveles (ej: r--, rw-, rwx, r-x)\n");
    return;
  }
  
  // Intentar parsear como número decimal de 1 dígito (0-7)
  char *end;
  long octal_val = strtol(perm, &end, 10);
  
  if (end != perm && *end == '\0' && strlen(perm) == 1 && octal_val >= 0 && octal_val <= 7) {
    // Es un número decimal válido de 1 dígito (0-7)
    // Usar directamente como permisos para protection
    if (octal_val & 4)  // Bit de lectura (4)
      protection |= PROT_READ;
    if (octal_val & 2)  // Bit de escritura (2)
      protection |= PROT_WRITE;
    if (octal_val & 1)  // Bit de ejecución (1)
      protection |= PROT_EXEC;
  } else if (strlen(perm) == 3 && 
             (perm[0] == 'r' || perm[0] == '-') &&
             (perm[1] == 'w' || perm[1] == '-') &&
             (perm[2] == 'x' || perm[2] == '-')) {
    // Formato rwx para replicar en los 3 niveles
    if (perm[0] == 'r')
      protection |= PROT_READ;
    if (perm[1] == 'w')
      protection |= PROT_WRITE;
    if (perm[2] == 'x')
      protection |= PROT_EXEC;
  } else {
    fprintf(stderr, "Permisos inválidos: %s\n", perm);
    fprintf(stderr, "Usa formato octal (ej: 7, 6, 4) o rwx (ej: r--, rw-, rwx, r-x)\n");
    return;
  }
  
  void *p = mapear_fichero(tr[1], protection);
  if (p == NULL) {
    perror("Imposible mapear fichero");
  } else {
    printf("Fichero %s mapeado en %p\n", tr[1], p);
  }
}

/* ============ FREE ============ */

void cmd_free(char *tr[]) {
  if (!tr || !tr[1]) {
    fprintf(stderr, "Uso: free <addr>\n");
    return;
  }
  void *addr = str_to_pointer(tr[1]);
  if (!addr) {
    fprintf(stderr, "Dirección inválida\n");
    return;
  }

  MemBlock *blk = buscar_bloque_addr(addr);
  if (!blk) {
    printf("Dirección %p no encontrada en bloques gestionados\n", addr);
    return;
  }

  switch (blk->type) {
  case MB_MALLOC:
    if (eliminar_nodo_malloc_addr(addr)) {
      printf("Bloque malloc en %p liberado\n", addr);
    } else {
      printf("Error liberando bloque malloc en %p\n", addr);
    }
    break;

  case MB_SHARED: {
    NodoShared *ns = L.head;
    while (ns) {
      if (ns->direccion == addr) {
        do_shared_free(ns->clave);
        return;
      }
      ns = ns->sig;
    }
    printf("Error: bloque shared en %p no encontrado\n", addr);
    break;
  }

  case MB_MMAP:
    if (eliminar_nodo_mmap_addr(addr)) {
      printf("Bloque mmap en %p desmapeado\n", addr);
    } else {
      printf("Error desmapeando bloque mmap en %p\n", addr);
    }
    break;

  default:
    printf("Tipo de bloque desconocido\n");
    break;
  }
}

/* ============ MEMFILL ============ */

void *str_to_pointer(char *s) {
  void *p = NULL;
  char *end;
  if (!s)
    return NULL;
  if (sscanf(s, "%p", &p) == 1)
    return p;
  unsigned long v = strtoul(s, &end, 0);
  if (end == s)
    return NULL;
  return (void *)(uintptr_t)v;
}

static void memfill_block(void *p, size_t cont, unsigned char byte) {
  unsigned char *arr = (unsigned char *)p;
  for (size_t i = 0; i < cont; ++i)
    arr[i] = byte;
}

void cmd_memfill(char *tr[]) {
  if (tr == NULL || tr[1] == NULL || tr[2] == NULL || tr[3] == NULL) {
    fprintf(stderr, "Uso: memfill <addr> <cont> <ch>\n");
    return;
  }

  void *addr = str_to_pointer(tr[1]);
  if (addr == NULL && tr[1][0] != '0') {
    fprintf(stderr, "Dirección inválida: %s\n", tr[1]);
    return;
  }

  MemBlock *blk = buscar_bloque_addr(addr);
  if (!blk) {
    fprintf(stderr, "Advertencia: dirección %p no está en bloques gestionados\n", addr);
    fprintf(stderr, "¿Seguro que quieres continuar? (sin protección)\n");
  }

  char *end;
  unsigned long cnt = strtoul(tr[2], &end, 10);
  if (end == tr[2]) {
    fprintf(stderr, "Cont inválido: %s\n", tr[2]);
    return;
  }

  unsigned long val;
  if (tr[3][0] != '\0' && tr[3][1] == '\0') {
    val = (unsigned char)tr[3][0];
  } else {
    errno = 0;
    val = strtoul(tr[3], &end, 0);
    if (end == tr[3] && errno != 0) {
      fprintf(stderr, "Valor ch inválido: %s\n", tr[3]);
      return;
    }
  }

  memfill_block(addr, (size_t)cnt, (unsigned char)(val & 0xFF));
  printf("Rellenados %lu bytes en %p con 0x%02lx\n", cnt, addr,
         (unsigned long)(val & 0xFF));
}

/* ============ MEMDUMP ============ */

void cmd_memdump(char *tr[]) {
  if (tr == NULL || tr[1] == NULL || tr[2] == NULL) {
    fprintf(stderr, "Uso: memdump <addr> <cont>\n");
    return;
  }

  void *addr = str_to_pointer(tr[1]);
  if (addr == NULL && tr[1][0] != '0') {
    fprintf(stderr, "Dirección inválida: %s\n", tr[1]);
    return;
  }

  MemBlock *blk = buscar_bloque_addr(addr);
  if (!blk) {
    fprintf(stderr, "Advertencia: dirección %p no está en bloques gestionados\n", addr);
    fprintf(stderr, "¿Seguro que quieres continuar? (sin protección)\n");
  }

  char *end;
  unsigned long cnt = strtoul(tr[2], &end, 10);
  if (end == tr[2]) {
    fprintf(stderr, "Cont inválido: %s\n", tr[2]);
    return;
  }

  unsigned char *p = (unsigned char *)addr;
  unsigned long i = 0;

  while (i < cnt) {
    unsigned long line = (cnt - i) < 16 ? (cnt - i) : 16;
    printf("%p: ", (void *)(p + i));
    for (unsigned long j = 0; j < 16; ++j) {
      if (j < line)
        printf("%02x ", p[i + j]);
      else
        printf("   ");
    }
    printf(" ");
    for (unsigned long j = 0; j < line; ++j) {
      unsigned char c = p[i + j];
      if (c == '\n')
        printf("\\n");
      else if (c == '\t')
        printf("\\t");
      else if (c == '\r')
        printf("\\r");
      else if (isprint(c))
        printf("%c", c);
      else
        printf(" ");
    }
    printf("\n");
    i += line;
  }
}

static void mem_print_funcs(void) {
  void *prog_funcs[3] = {(void *)cmd_malloc, (void *)cmd_mmap,
                         (void *)cmd_shared};
  void *lib_funcs[3] = {(void *)printf, (void *)malloc, (void *)open};

  printf("Funciones del programa:\n");
  for (int i = 0; i < 3; ++i)
    printf("  %p\n", prog_funcs[i]);
  printf("Funciones de librería:\n");
  for (int i = 0; i < 3; ++i)
    printf("  %p\n", lib_funcs[i]);
}

static void mem_print_vars(void) {
  extern char **environ;
  int ext_var1, ext_var2;
  static int static_var1, static_var2;
  static int static_init1 = 10, static_init2 = 20;

  printf("Variables externas:\n");
  printf("  %p\n", (void *)&global_ext);
  printf("  %p\n", (void *)&ext_var1);
  printf("  %p\n", (void *)&ext_var2);

  printf("Variables externas inicializadas:\n");
  printf("  %p\n", (void *)&global_ext_init);
  printf("  %p\n", (void *)environ);
  printf("  %p\n", (void *)&static_init);

  printf("Variables static:\n");
  printf("  %p\n", (void *)&static_uninit);
  printf("  %p\n", (void *)&static_var1);
  printf("  %p\n", (void *)&static_var2);

  printf("Variables static inicializadas:\n");
  printf("  %p\n", (void *)&static_init);
  printf("  %p\n", (void *)&static_init1);
  printf("  %p\n", (void *)&static_init2);

  {
    int auto1 = 0;
    int auto2 = 1;
    char buf[TAM];
    printf("Variables automáticas:\n");
    printf("  %p\n", (void *)&auto1);
    printf("  %p\n", (void *)&auto2);
    printf("  %p\n", (void *)buf);
  }
}

void do_pmap(void) {
  char cmd[256];
  int r = snprintf(cmd, sizeof(cmd),
                   "pmap %d 2>/dev/null || vmmap %d 2>/dev/null || echo "
                   "'pmap/vmmap no disponible'",
                   (int)getpid(), (int)getpid());
  if (r < 0) {
    perror("snprintf");
    return;
  }
  if ((size_t)r >= sizeof(cmd)) {
    const char *fallback = "pmap $(/bin/echo $PPID) 2>/dev/null || echo "
                           "'pmap/vmmap no disponible'";
    system(fallback);
    return;
  }
  system(cmd);
}

void cmd_mem(char *tr[]) {
  if (tr == NULL || tr[1] == NULL) {
    imprimir_lista_bloques();
    return;
  }

  if (strcmp(tr[1], "-funcs") == 0) {
    mem_print_funcs();
    return;
  }

  if (strcmp(tr[1], "-vars") == 0) {
    mem_print_vars();
    return;
  }

  if (strcmp(tr[1], "-blocks") == 0) {
    imprimir_lista_bloques();
    return;
  }

  if (strcmp(tr[1], "-all") == 0) {
    mem_print_funcs();
    mem_print_vars();
    imprimir_lista_bloques();
    return;
  }

  if (strcmp(tr[1], "-pmap") == 0) {
    do_pmap();
    return;
  }

  fprintf(stderr, "Uso: mem [-funcs|-vars|-blocks|-all|-pmap]\n");
}

/* ============ READFILE / WRITEFILE ============ */

ssize_t leer_fichero(char *f, void *p, size_t cont) {
  if (!f || !p) {
    errno = EINVAL;
    return -1;
  }
  int df = open(f, O_RDONLY);
  if (df == -1)
    return -1;
  struct stat st;
  if (cont == (size_t)-1) {
    if (fstat(df, &st) == -1) {
      close(df);
      return -1;
    }
    cont = (size_t)st.st_size;
  }
  ssize_t total = 0;
  while ((size_t)total < cont) {
    ssize_t r = read(df, (char *)p + total, cont - (size_t)total);
    if (r == 0)
      break;
    if (r == -1) {
      if (errno == EINTR)
        continue;
      close(df);
      return -1;
    }
    total += r;
  }
  close(df);
  return total;
}

static ssize_t leer_de_df(int df, void *p, size_t cont) {
  if (df < 0 || !p) {
    errno = EINVAL;
    return -1;
  }
  ssize_t total = 0;
  while ((size_t)total < cont) {
    ssize_t r = read(df, (char *)p + total, cont - (size_t)total);
    if (r == 0)
      break;
    if (r == -1) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    total += r;
  }
  return total;
}

static ssize_t escribir_a_df(int df, const void *p, size_t cont) {
  if (df < 0 || !p) {
    errno = EINVAL;
    return -1;
  }
  ssize_t total = 0;
  while ((size_t)total < cont) {
    ssize_t w = write(df, (const char *)p + total, cont - (size_t)total);
    if (w == -1) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    total += w;
  }
  return total;
}

void cmd_readfile(char *tr[]) {
  if (!tr || !tr[1] || !tr[2]) {
    fprintf(stderr, "Uso: readfile <file> <addr> [cont]\n");
    return;
  }
  void *addr = str_to_pointer(tr[2]);
  if (!addr) {
    fprintf(stderr, "Dirección inválida\n");
    return;
  }
  size_t cont = (tr[3]) ? (size_t)strtoul(tr[3], NULL, 10) : (size_t)-1;
  ssize_t n = leer_fichero(tr[1], addr, cont);
  if (n == -1)
    perror("readfile");
  else
    printf("Leídos %zd bytes de %s en %p\n", n, tr[1], addr);
}

void cmd_writefile(char *tr[]) {
  if (!tr || !tr[1] || !tr[2] || !tr[3]) {
    fprintf(stderr, "Uso: writefile <file> <addr> <cont>\n");
    return;
  }
  void *addr = str_to_pointer(tr[2]);
  if (!addr) {
    fprintf(stderr, "Dirección inválida\n");
    return;
  }
  size_t cont = (size_t)strtoul(tr[3], NULL, 10);
  int df = open(tr[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (df == -1) {
    perror("open");
    return;
  }
  ssize_t w = escribir_a_df(df, addr, cont);
  if (w == -1)
    perror("writefile");
  else
    printf("Escritos %zd bytes en %s\n", w, tr[1]);
  close(df);
}

void cmd_read(char *tr[]) {
  if (!tr || !tr[1] || !tr[2] || !tr[3]) {
    fprintf(stderr, "Uso: read <df> <addr> <cont>\n");
    return;
  }
  int df = atoi(tr[1]);
  void *addr = str_to_pointer(tr[2]);
  size_t cont = (size_t)strtoul(tr[3], NULL, 10);
  ssize_t n = leer_de_df(df, addr, cont);
  if (n == -1)
    perror("read");
  else
    printf("Leídos %zd bytes del descriptor %d\n", n, df);
}

void cmd_write(char *tr[]) {
  if (!tr || !tr[1] || !tr[2] || !tr[3]) {
    fprintf(stderr, "Uso: write <df> <addr> <cont>\n");
    return;
  }
  int df = atoi(tr[1]);
  void *addr = str_to_pointer(tr[2]);
  size_t cont = (size_t)strtoul(tr[3], NULL, 10);
  ssize_t n = escribir_a_df(df, addr, cont);
  if (n == -1)
    perror("write");
  else
    printf("Escritos %zd bytes en el descriptor %d\n", n, df);
}

/* ============ RECURSE ============ */

static void recursiva(int n) {
  char automatico[TAM];
  static char estatico[TAM];

  printf(
      "parametro n=%3d en %p, array automatico en %p, array estatico en %p\n",
      n, (void *)&n, (void *)automatico, (void *)estatico);

  if (n > 0)
    recursiva(n - 1);
}

void cmd_recurse(char *tr[]) {
  if (tr == NULL || tr[1] == NULL) {
    fprintf(stderr, "Uso: recurse <n>\n");
    return;
  }

  char *end;
  long n = strtol(tr[1], &end, 10);
  if (end == tr[1]) {
    fprintf(stderr, "Parámetro inválido: %s\n", tr[1]);
    return;
  }
  if (n < 0) {
    fprintf(stderr, "n debe ser >= 0\n");
    return;
  }

  recursiva((int)n);
}