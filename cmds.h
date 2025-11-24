#ifndef CMDS_H
#define CMDS_H

// estructura para comandos
struct cmd {
    char *nombre;
    void (*pfuncion)(char **);
    char *help;
};

extern struct cmd cmds[];

#endif