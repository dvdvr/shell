#ifndef P1_H
#define P1_H

int esDirectorio(char *dir);
void cmd_create(char *tr[]);
void cmd_setdirparams(char *tr[]);
void cmd_getdirparams(char **args);
void mostrar_info_archivo(const char *ruta, const char *nombre);
void listar_directorio(const char *ruta, int mostrar_cabecera);
void cmd_dir(char *tr[]);
void cmd_erase(char *tr[]);
void eliminarRecursivo(const char *path);
void cmd_delrec(char *tr[]);
void cmd_lseek(char *tr[]);
void cmd_writestr(char *tr[]);
char letraTF(mode_t m);
char *convierteModo2(mode_t m);

#endif