#ifndef P0_H
#define P0_H

extern int terminado; // flag para terminar el shell

void prompt();
char *leer_entrada();
int trocear_cad(char *cadena, char *tr[]);
void procesar_entrada(char *cadena_entrada, char *tr[]);
void cmd_authors(char *tr[]);
void cmd_getpid(char *tr[]);
void cmd_chdir(char *tr[]);
void cmd_getcwd(char *tr[]);
void cmd_date(char *tr[]);
void cmd_historic(char *tr[]);
void add_to_historic(const char *cmd);
void free_historic();
void añadir_fichero(int fd, const char *name, int mode);
void cmd_listopen(char *tr[]);
void cmd_help(char *tr[]);
void cmd_open(char *tr[]);
void eliminar_fichero(int fd);
void cmd_close(char *tr[]);
void cmd_dup(char *tr[]);
void read_file(const char *path, char *buf, size_t size);
void cmd_infosys(char *tr[]);
void cmd_exit(char *tr[]);

#endif