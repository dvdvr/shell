#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <time.h>
#include <errno.h>

#include "p0.h"
#include "p1.h"
#include "p2.h"

#define TAM_ARRAY 4096   // tamaño máximo de array de argumentos

int terminado = 0;

int main()
{
    añadir_fichero(0, "stdin", O_RDONLY);
    añadir_fichero(1, "stdout", O_WRONLY);
    añadir_fichero(2, "stderr", O_WRONLY);
    char *tr[TAM_ARRAY];
    while (!terminado)
    {
        prompt();
        char *cadena_entrada = leer_entrada();
        if (cadena_entrada == NULL)
            continue;
        procesar_entrada(cadena_entrada, tr);
        free(cadena_entrada);
    }
    free_historic();
    return 0;
}