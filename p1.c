#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <dirent.h>
#include <time.h>
#include <pwd.h>
#include <grp.h>
#include <limits.h>

#include "p0.h"
#include "p1.h"
#include "cmds.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

typedef struct
{
    int formato;   // 1 = largo, 0 = corto
    int enlaces;   // 1 = mostrar, 0 = no
    int ocultos;   // 1 = mostrar, 0 = no
    int recursion; // 0 = no recursion, 1 = rec despues, 2 = rec antes
} dir_params_t;

dir_params_t dirparams;

int esDirectorio(char *dir) // para saber si algo es directorio o no
{
    struct stat s;
    if (lstat(dir, &s) == -1) // si no puedo acceder: para mi no es directorio
        return 0;
    return (S_ISDIR(s.st_mode));
}

void cmd_create(char *tr[])
{
    if (tr[1] == NULL)
    {
        fprintf(stderr, "Uso: create [-f nombre | nombre]\n");
        return;
    }

    if (strcmp(tr[1], "-f") == 0)
    {
        if (tr[2] == NULL)
        {
            fprintf(stderr, "Uso: create -f nombre\n");
            return;
        }
        int df = open(tr[2], O_CREAT | O_EXCL | O_WRONLY, 0644);
        if (df == -1)
        {
            perror("Error al crear el fichero");
            return;
        }
        close(df);
    }
    else
    {
        if (mkdir(tr[1], 0777) == -1)
        {
            perror("Error al crear el directorio");
            return;
        }
    }
}

void cmd_setdirparams(char *tr[])
{
    if (tr[1] == NULL)
    {
        cmd_getdirparams(tr);
        return;
    }

    if (strcmp(tr[1], "long") == 0)
        dirparams.formato = 1;
    else if (strcmp(tr[1], "short") == 0)
        dirparams.formato = 0;
    else if (strcmp(tr[1], "link") == 0)
        dirparams.enlaces = 1;
    else if (strcmp(tr[1], "nolink") == 0)
        dirparams.enlaces = 0;
    else if (strcmp(tr[1], "hid") == 0)
        dirparams.ocultos = 1;
    else if (strcmp(tr[1], "nohid") == 0)
        dirparams.ocultos = 0;
    else if (strcmp(tr[1], "reca") == 0)
        dirparams.recursion = 1;
    else if (strcmp(tr[1], "recb") == 0)
        dirparams.recursion = 2;
    else if (strcmp(tr[1], "norec") == 0)
        dirparams.recursion = 0;
    else
    {
        printf("Parámetro desconocido: %s\n", tr[1]);
    }
    cmd_getdirparams(tr);
}

void cmd_getdirparams(char *tr[])
{
    printf("Listado: %s, ", dirparams.formato ? "largo" : "corto");
    printf("%s, ", dirparams.enlaces ? "con links" : "sin links");
    printf("%s, ", dirparams.ocultos ? "con ficheros ocultos" : "sin ficheros ocultos");
    switch (dirparams.recursion)
    {
    case 0:
        printf("no recursivo\n");
        break;
    case 1:
        printf("recursivo (despues)\n");
        break;
    case 2:
        printf("recursivo (antes)\n");
        break;
    }
}

void mostrar_info_archivo(const char *ruta, const char *nombre)
{
    struct stat st;
    int ret;

    ret = dirparams.enlaces ? stat(ruta, &st) : lstat(ruta, &st);
    if (ret == -1)
    {
        perror(ruta);
        return;
    }

    if (dirparams.formato == 0)
    {
        // formato corto
        printf("%-25s %10ld bytes\n", nombre, (long)st.st_size);
    }
    else
    {
        // formato largo
        char *permisos = convierteModo2(st.st_mode);
        struct passwd *pw = getpwuid(st.st_uid);
        struct group *gr = getgrgid(st.st_gid);
        char fecha[20];
        strftime(fecha, sizeof(fecha), "%Y-%m-%d %H:%M", localtime(&st.st_mtime));

        printf("%s %3ld %-8s %-8s %8ld %s %s",
               permisos,
               (long)st.st_nlink,
               pw ? pw->pw_name : "?",
               gr ? gr->gr_name : "?",
               (long)st.st_size,
               fecha,
               nombre);

        // si es enlace simbolico y no seguimos enlaces, mostrar destino
        if (S_ISLNK(st.st_mode) && !dirparams.enlaces)
        {
            char enlace[PATH_MAX];
            ssize_t len = readlink(ruta, enlace, sizeof(enlace) - 1);
            if (len != -1)
            {
                enlace[len] = '\0';
                printf(" -> %s", enlace);
            }
        }
        printf("\n");
    }
}

// Lista el contenido de 'ruta'. Si mostrar_cabecera==1 imprime la cabecera [ruta].
void listar_directorio(const char *ruta, int mostrar_cabecera)
{
    DIR *dir;
    struct dirent *entry;
    char fullpath[PATH_MAX];

    dir = opendir(ruta);
    if (!dir) {
        perror(ruta);
        return;
    }

    if (mostrar_cabecera)
        printf("[%s]\n", ruta);

    while ((entry = readdir(dir)) != NULL) {
        if (!dirparams.ocultos && entry->d_name[0] == '.')
            continue;

        snprintf(fullpath, sizeof(fullpath), "%s/%s", ruta, entry->d_name);
        mostrar_info_archivo(fullpath, entry->d_name);
    }
    closedir(dir);

    if (dirparams.recursion != 0) {
        dir = opendir(ruta);
        if (!dir) return;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;
            snprintf(fullpath, sizeof(fullpath), "%s/%s", ruta, entry->d_name);
            if (esDirectorio(fullpath)) {
                listar_directorio(fullpath, 1);
            }
        }
        closedir(dir);
    }
}

// cmd_dir: sin -d, mostrar info del elemento; con -d, si es dir listar su contenido.
void cmd_dir(char *tr[])
{
    int modo_d = 0;
    int any_name = 0;

    // detectar flag -d y si hay nombres
    for (int k = 1; tr[k] != NULL; k++) {
        if (strcmp(tr[k], "-d") == 0) modo_d = 1;
        else any_name = 1;
    }

    // sin nombres: mostrar contenido cwd
    if (!any_name) {
        char ruta_abs[PATH_MAX];
        if (getcwd(ruta_abs, sizeof(ruta_abs)) != NULL) {
            printf("[%s]\n", ruta_abs);
            listar_directorio(ruta_abs, 0); // ya mostramos la cabecera aquí
        } else {
            listar_directorio(".", 1);
        }
        return;
    }

    // procesar cada argumento (ignorar "-d")
    for (int i = 1; tr[i] != NULL; i++) {
        if (strcmp(tr[i], "-d") == 0) continue;

        if (modo_d && esDirectorio(tr[i])) {
            // -d y directorio listar su contenido
            char ruta_abs[PATH_MAX];
            if (realpath(tr[i], ruta_abs) != NULL)
                listar_directorio(ruta_abs, 1);
            else
                listar_directorio(tr[i], 1);
        } else {
            // sin -d o no es directorio, info del propio elemento
            mostrar_info_archivo(tr[i], tr[i]);
        }
    }
}

void cmd_erase(char *tr[])
{
    if (tr[1] == NULL)
    {
        // Sin argumentos: mostrar el directorio actual
        cmd_getcwd(tr);
        return;
    }

    for (int i = 1; tr[i] != NULL; i++)
    {
        // Si es un directorio intentar borrarlo con rmdir()
        if (esDirectorio(tr[i]))
        {
            if (rmdir(tr[i]) != 0)
                perror(tr[i]);
        }
        // Si no es directorio (o no se puede acceder) intentar borrar como archivo
        else
        {
            if (remove(tr[i]) != 0)
                perror(tr[i]);
        }
    }
}

void eliminarRecursivo(const char *path)
{
    struct stat st;
    if (lstat(path, &st) == -1)
    {
        perror(path);
        return;
    }

    // Si es un directorio
    if (S_ISDIR(st.st_mode))
    {
        DIR *dir = opendir(path);
        if (dir == NULL)
        {
            perror(path);
            return;
        }

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL)
        {
            // Saltar "." y ".."
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;

            // Construir ruta completa
            char fullpath[1024];
            snprintf(fullpath, sizeof(fullpath), "%s/%s", path, entry->d_name);

            // Llamada recursiva
            eliminarRecursivo(fullpath);
        }

        closedir(dir);

        // Finalmente eliminar el directorio vacío
        if (rmdir(path) != 0)
            perror(path);
    }
    // Si es un archivo o enlace simbólico → eliminarlo
    else
    {
        if (remove(path) != 0)
            perror(path);
    }
}

void cmd_delrec(char *tr[])
{
    if (tr[1] == NULL)
    {
        fprintf(stderr, "Uso: delrec <archivo|directorio> [más...]\n");
        return;
    }

    for (int i = 1; tr[i] != NULL; i++)
    {
        eliminarRecursivo(tr[i]);
    }
}

void cmd_lseek(char *tr[])
{
    if (tr[1] == NULL || tr[2] == NULL || tr[3] == NULL)
    {
        fprintf(stderr, "Uso: lseek <df> <off> <ref>\n");
        fprintf(stderr, "ref = SEEK_SET | SEEK_CUR | SEEK_END\n");
        return;
    }

    int df = atoi(tr[1]);
    off_t off = atol(tr[2]);
    int ref;

    if (strcmp(tr[3], "SEEK_SET") == 0)
        ref = SEEK_SET;
    else if (strcmp(tr[3], "SEEK_CUR") == 0)
        ref = SEEK_CUR;
    else if (strcmp(tr[3], "SEEK_END") == 0)
        ref = SEEK_END;
    else
    {
        fprintf(stderr, "Referencia inválida: %s (usa SEEK_SET, SEEK_CUR o SEEK_END)\n", tr[3]);
        return;
    }

    off_t newpos = lseek(df, off, ref);
    if (newpos == (off_t)-1)
    {
        perror("Error en lseek");
        return;
    }

    printf("Nueva posición del descriptor %d: %ld\n", df, (long)newpos);
}

void cmd_writestr(char *tr[])
{
    if (tr[1] == NULL || tr[2] == NULL)
    {
        fprintf(stderr, "Uso: writestr <df> <string>\n");
        return;
    }

    int df = atoi(tr[1]);
    const char *str = tr[2];
    ssize_t len = strlen(str);

    ssize_t written = write(df, str, len);
    if (written == -1)
    {
        perror("Error al escribir");
        return;
    }

    printf("Escritos %zd bytes en el descriptor %d\n", written, df);
}

char letraTF(mode_t m)
{
    switch (m & S_IFMT)
    { /*and bit a bit con los bits de formato,0170000 */
    case S_IFSOCK:
        return 's'; /*socket */
    case S_IFLNK:
        return 'l'; /*symbolic link*/
    case S_IFREG:
        return '-'; /* fichero normal*/
    case S_IFBLK:
        return 'b'; /*block device*/
    case S_IFDIR:
        return 'd'; /*directorio */
    case S_IFCHR:
        return 'c'; /*char device*/
    case S_IFIFO:
        return 'p'; /*pipe*/
    default:
        return '?'; /*desconocido, no deberia aparecer*/
    }
}

char *convierteModo2(mode_t m)
{
    static char permisos[12];
    strcpy(permisos, "---------- ");

    permisos[0] = letraTF(m);
    if (m & S_IRUSR)
        permisos[1] = 'r'; /*propietario*/
    if (m & S_IWUSR)
        permisos[2] = 'w';
    if (m & S_IXUSR)
        permisos[3] = 'x';
    if (m & S_IRGRP)
        permisos[4] = 'r'; /*grupo*/
    if (m & S_IWGRP)
        permisos[5] = 'w';
    if (m & S_IXGRP)
        permisos[6] = 'x';
    if (m & S_IROTH)
        permisos[7] = 'r'; /*resto*/
    if (m & S_IWOTH)
        permisos[8] = 'w';
    if (m & S_IXOTH)
        permisos[9] = 'x';
    if (m & S_ISUID)
        permisos[3] = 's'; /*setuid, setgid y stickybit*/
    if (m & S_ISGID)
        permisos[6] = 's';
    if (m & S_ISVTX)
        permisos[9] = 't';

    return permisos;
}