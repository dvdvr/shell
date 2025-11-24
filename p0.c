/* author: David Vazquez Regueira */
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <time.h>
#include <errno.h>

#include "p0.h"
#include "cmds.h"

#define TAM_ARRAY 4096   // tamaño máximo de array de argumentos
#define MAX_CMD_LEN 1024 // longitud máxima de un comando
#define MAX_OPEN 64      // número máximo de ficheros abiertos

char **historic = NULL; // array dinámico para el histórico
int historic_size = 0;  // cantidad de comandos guardados

// estructura para ficheros abiertos
typedef struct
{
    int fd;         // descriptor
    char name[256]; // nombre del fichero
    int mode;       // modo de apertura
} OpenFile;

static OpenFile open_files[MAX_OPEN]; // array de ficheros abiertos
static int open_count = 0;            // cantidad de ficheros abiertos

// estructura de parametros para el setdirparams

void prompt()
{
    printf("&& ");
    fflush(stdout);
}

char *leer_entrada()
{
    int tam = 100;
    char *cadena_entrada = malloc(tam);
    if (fgets(cadena_entrada, tam, stdin) == NULL)
    {
        printf("ERROR: No se han leido caracteres\n");
        free(cadena_entrada);
        return NULL;
    }
    return cadena_entrada;
}

void procesar_entrada(char *cadena_entrada, char *tr[])
{
    // copia la entrada antes de modificarla con strtok
    char copia[MAX_CMD_LEN];
    strcpy(copia, cadena_entrada);

    int ntr = trocear_cad(cadena_entrada, tr);
    if (ntr == 0)
        return;

    // no guarda $historic en el histórico
    if (strcmp(tr[0], "historic") != 0)
    {
        add_to_historic(copia);
    }

    for (int i = 0; cmds[i].nombre != NULL; i++)
    {
        if (strcmp(tr[0], cmds[i].nombre) == 0)
        {
            cmds[i].pfuncion(tr);
            return;
        }
    }
    printf("Comando no reconocido: %s\n", tr[0]);
}

int trocear_cad(char *cadena, char *tr[])
{
    int i = 1;
    if ((tr[0] = strtok(cadena, " \n\t")) == NULL)
        return 0;
    while ((tr[i] = strtok(NULL, " \n\t")) != NULL)
        i++;
    return i;
}

// muestra información del autor
void cmd_authors(char *tr[])
{
    if (tr[1] == NULL)
    {
        printf("David Vazquez Regueira: d.vazquezr@udc.es\n");
    }
    else if (strcmp(tr[1], "-l") == 0)
    {
        printf("d.vazquezr@udc.es\n");
    }
    else if (strcmp(tr[1], "-n") == 0)
    {
        printf("David Vazquez Regueira\n");
    }
}

// muestra el PID del proceso o proceso padre
void cmd_getpid(char *tr[])
{
    if (tr[1] == NULL)
    {
        printf("PID de shell: %d\n", getpid());
    }
    else if (strcmp(tr[1], "-p") == 0)
    {
        printf("PID del padre del shell: %d\n", getppid());
    }
}

// cambia de directorio o muestra el actual
void cmd_chdir(char *tr[])
{
    char cwd[TAM_ARRAY];

    if (tr[1] == NULL)
    {
        if (getcwd(cwd, sizeof(cwd)) != NULL)
            printf("Directorio actual: %s\n", cwd);
    }
    else if (chdir(tr[1]) == 0)
    {
        if (getcwd(cwd, sizeof(cwd)) != NULL)
            printf("Directorio nuevo: %s\n", cwd);
    }
    else
    {
        perror("No se pudo cambiar de directorio");
    }
}

// muestra el directorio actual
void cmd_getcwd(char *tr[])
{
    (void)tr;
    char cwd[TAM_ARRAY];
    if (getcwd(cwd, sizeof(cwd)) != NULL)
        printf("Directorio actual: %s\n", cwd);
    else
        perror("getcwd() error");
}

// muestra fecha y/o hora
void cmd_date(char *tr[])
{
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    char buf[64];
    if (tr[1] == NULL)
    {
        if ((strcmp(tr[0], "hour") == 0))
        {
            // solo hora
            strftime(buf, sizeof(buf), "%H:%M:%S", &tm);
            printf("%s\n", buf);
        }
        else
        {
            // formato fecha + hora
            strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M:%S", &tm);
            printf("%s\n", buf);
        }
    }
    else if (strcmp(tr[1], "-d") == 0)
    {
        // solo fecha
        strftime(buf, sizeof(buf), "%d/%m/%Y", &tm);
        printf("%s\n", buf);
    }
    else if (strcmp(tr[1], "-t") == 0)
    {
        // solo hora
        strftime(buf, sizeof(buf), "%H:%M:%S", &tm);
        printf("%s\n", buf);
    }
}

// añade un comando al histórico
void add_to_historic(const char *cmd)
{
    // reserva espacio para un nuevo puntero
    historic = realloc(historic, (historic_size + 1) * sizeof(char *));
    if (!historic)
    {
        perror("realloc");
        exit(1);
    }

    // copia el comando
    historic[historic_size] = strdup(cmd);
    if (!historic[historic_size])
    {
        perror("strdup");
        exit(1);
    }

    historic_size++;
}

// gestiona el histórico de comandos
void cmd_historic(char *tr[])
{
    if (tr[1] == NULL)
    {
        // imprime el histórico
        for (int i = 0; i < historic_size; i++)
        {
            printf("%d %s", i, historic[i]);
        }
    }
    else if (strcmp(tr[1], "-count") == 0)
    {
        // muestra el número de comandos en el histórico
        printf("Hay %d comandos en el histórico\n", historic_size);
    }
    else if (strcmp(tr[1], "-clear") == 0)
    {
        // limpia el histórico
        for (int i = 0; i < historic_size; i++)
        {
            free(historic[i]);
        }
        free(historic);
        historic = NULL;
        historic_size = 0;
        printf("Histórico borrado\n");
    }
    else
    {
        int n = atoi(tr[1]);

        if (n > 0)
        {
            // repite el comando número n del histórico
            if (n <= historic_size)
            {
                printf("Ejecutando: %s", historic[n - 1]);

                // evita loop infinito
                char buffer[MAX_CMD_LEN];
                strcpy(buffer, historic[n - 1]);

                char *args[64];
                procesar_entrada(buffer, args);
            }
            else
            {
                printf("No existe el comando %d en el histórico\n", n);
            }
        }
        else if (n < 0)
        {
            // muestra los últimos |n| comandos
            int lastN = -n;
            if (lastN > historic_size)
                lastN = historic_size;

            for (int i = historic_size - lastN; i < historic_size; i++)
            {
                printf("%d %s", i + 1, historic[i]);
            }
        }
        else
        {
            printf("Uso: historic [N|-N|-count|-clear]\n");
        }
    }
}

// libera la memoria del histórico
void free_historic()
{
    for (int i = 0; i < historic_size; i++)
    {
        free(historic[i]);
    }
    free(historic);
}

// añade un fichero a la lista
void añadir_fichero(int fd, const char *name, int mode)
{
    if (open_count >= MAX_OPEN)
    {
        fprintf(stderr, "Lista de ficheros abiertos llena\n");
        return;
    }
    open_files[open_count].fd = fd;
    strncpy(open_files[open_count].name, name, sizeof(open_files[open_count].name) - 1);
    open_files[open_count].mode = mode;
    open_count++;
}

// abre un fichero
void cmd_open(char *tr[])
{
    int i, fd, mode = 0;
    int accmode = 0;
    if (tr[1] == NULL)
    {
        cmd_listopen(tr);
        return;
    }
    for (i = 2; tr[i] != NULL; i++)
    {
        if (!strcmp(tr[i], "cr"))
            mode |= O_CREAT;
        else if (!strcmp(tr[i], "ex"))
            mode |= O_EXCL;
        else if (!strcmp(tr[i], "ro"))
            accmode = O_RDONLY;
        else if (!strcmp(tr[i], "wo"))
            accmode = O_WRONLY;
        else if (!strcmp(tr[i], "rw"))
            accmode = O_RDWR;
        else if (!strcmp(tr[i], "ap"))
            mode |= O_APPEND;
        else if (!strcmp(tr[i], "tr"))
            mode |= O_TRUNC;
        else
            break;
    }
    // Si no se especifica modo de acceso, por defecto O_RDONLY
    if (accmode == 0)
        accmode = O_RDONLY;
    mode |= accmode;

    if ((fd = open(tr[1], mode, 0777)) == -1)
    {
        perror("Imposible abrir fichero");
    }
    else
    {
        // Obtiene el modo real de apertura usando fcntl
        int real_mode = fcntl(fd, F_GETFL);
        if (real_mode == -1)
        {
            perror("fcntl");
            close(fd);
            return;
        }
        añadir_fichero(fd, tr[1], real_mode);
    }
}

// elimina un fichero de la lista
void eliminar_fichero(int fd)
{
    for (int i = 0; i < open_count; i++)
    {
        if (open_files[i].fd == fd)
        {
            for (int j = i; j < open_count - 1; j++)
            {
                open_files[j] = open_files[j + 1];
            }
            open_count--;
            return;
        }
    }
}

// cierra un descriptor de fichero
void cmd_close(char *tr[])
{
    int df;
    if (tr[1] == NULL || (df = atoi(tr[1])) < 0)
    {
        cmd_listopen(tr);
        return;
    }
    if (close(df) == -1)
    {
        perror("Imposible cerrar descriptor");
    }
    else
    {
        eliminar_fichero(df);
        printf("Descriptor %d cerrado y eliminado de la lista.\n", df);
    }
}

// busca un fichero en la lista por su descriptor
static OpenFile *buscar_fichero(int fd)
{
    for (int i = 0; i < open_count; i++)
    {
        if (open_files[i].fd == fd)
            return &open_files[i];
    }
    return NULL;
}

// duplica un descriptor de fichero
void cmd_dup(char *tr[])
{
    int df, duplicado;
    char aux[512];
    // si no hay argumento , lista ficheros abiertos
    if (tr[1] == NULL || (df = atoi(tr[1])) < 0)
    {
        cmd_listopen(tr);
        return;
    }
    // busca descriptor original
    OpenFile *orig = buscar_fichero(df);
    if (!orig)
    {
        fprintf(stderr, "Descriptor %d no encontrado en la lista.\n", df);
        return;
    }
    duplicado = dup(df);
    if (duplicado == -1)
    {
        perror("Imposible duplicar descriptor");
        return;
    }
    // nombre nuevo: "dup <df> (<nombre original>)"
    snprintf(aux, sizeof(aux), "dup %d (%s)", df, orig->name);

    // añade a la lista de ficheros abiertos
    añadir_fichero(duplicado, aux, orig->mode);

    printf("Descriptor %d duplicado en %d\n", df, duplicado);
}

// lista ficheros abiertos
void cmd_listopen(char *tr[])
{
    (void)tr;
    printf("FD\tMODE\tNAME\n");
    for (int i = 0; i < open_count; i++)
    {
        int accmode = open_files[i].mode & O_ACCMODE;
        char mode[32] = "";

        if (open_files[i].mode & O_CREAT)
            strcat(mode, "cr ");
        if (open_files[i].mode & O_EXCL)
            strcat(mode, "ex ");
        if (open_files[i].mode & O_APPEND)
            strcat(mode, "ap ");
        if (open_files[i].mode & O_TRUNC)
            strcat(mode, "tr ");
        if (accmode == O_RDONLY)
            strcat(mode, "ro ");
        if (accmode == O_WRONLY)
            strcat(mode, "wo ");
        if (accmode == O_RDWR)
            strcat(mode, "rw ");

        printf("%d\t%s\t%s\n", open_files[i].fd, mode, open_files[i].name);
    }
}

// lee el contenido de un fichero en un buffer
void read_file(const char *path, char *buf, size_t size)
{
    int fd = open(path, O_RDONLY);
    if (fd == -1)
    {
        buf[0] = '\0';
        return;
    }
    ssize_t n = read(fd, buf, size - 1);
    if (n > 0)
        buf[n] = '\0';
    else
        buf[0] = '\0';
    close(fd);
    // quita salto de línea final si existe
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n')
        buf[len - 1] = '\0';
}

// muestra información del sistema
void cmd_infosys(char *tr[])
{
    (void)tr;
    char hostname[256];
    char version[512];
    char arch[64];

    if (gethostname(hostname, sizeof(hostname)) != 0)
    {
        strcpy(hostname, "unknown");
    }

#if defined(__x86_64__)
    strcpy(arch, "x86_64");
#elif defined(__i386__)
    strcpy(arch, "i386");
#elif defined(__aarch64__)
    strcpy(arch, "aarch64");
#elif defined(__arm__)
    strcpy(arch, "arm");
#else
    strcpy(arch, "unknown");
#endif

    read_file("/proc/version", version, sizeof(version));

    printf("%s (%s), OS: %s\n", hostname, arch, version);
}

// muestra ayuda de comandos
void cmd_help(char *tr[])
{
    if (tr[1] == NULL)
    {
        // lista todos los comandos
        printf("Comandos disponibles:\n");
        for (int i = 0; cmds[i].nombre != NULL; i++)
        {
            printf("%s  ", cmds[i].nombre);
        }
        printf("\nUse 'help [cmd]' para ver detalles de un comando específico.\n");
    }
    else
    {
        // busca un comando específico
        for (int i = 0; cmds[i].nombre != NULL; i++)
        {
            if (strcmp(tr[1], cmds[i].nombre) == 0)
            {
                printf("%s\n", cmds[i].help);
                return;
            }
        }
        printf("Comando '%s' no encontrado. Use 'help' para listar todos.\n", tr[1]);
    }
}

// cierra el shell
void cmd_exit(char *tr[])
{
    (void)tr;
    terminado = 1;
}