#ifndef P3_H
#define P3_H

#include <signal.h>

typedef struct {
    char *nombre;
    int senal;
} SEN;

void Cmd_fork(char *tr[]);
int BuscarVariable(char *var, char *e[]);
int CambiarVariable(char *var, char *valor, char *e[]);
int ValorSenal(char *sen);
char *NombreSenal(int sen);

#endif /* P3_H */