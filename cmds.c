#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include "cmds.h"

//p0
extern void cmd_authors(char **);
extern void cmd_getpid(char **);
extern void cmd_chdir(char **);
extern void cmd_getcwd(char **);
extern void cmd_date(char **);
extern void cmd_historic(char **);
extern void cmd_open(char **);
extern void cmd_close(char **);
extern void cmd_dup(char **);
extern void cmd_listopen(char **);
extern void cmd_infosys(char **);
extern void cmd_help(char **);
extern void cmd_exit(char **);
//p1
extern void cmd_create(char **);
extern void cmd_setdirparams(char **);
extern void cmd_getdirparams(char **);
extern void cmd_dir(char **);
extern void cmd_erase(char **);
extern void cmd_delrec(char **);
extern void cmd_lseek(char **);
extern void cmd_writestr(char **);
//p2
extern void cmd_malloc(char **);
extern void cmd_mmap(char **);
extern void cmd_shared(char **);
extern void cmd_free(char **);
extern void cmd_memfill(char **);
extern void cmd_memdump(char **);
extern void cmd_mem(char **);
extern void cmd_readfile(char **);
extern void cmd_writefile(char **);
extern void cmd_read(char **);
extern void cmd_write(char **);
extern void cmd_recurse(char **);
//p3
extern void cmd_uid(char **);
extern void cmd_envvar(char **);
extern void cmd_showenv(char **);
extern void cmd_fork(char **);
extern void cmd_exec(char **);
extern void cmd_jobs(char **);
extern void cmd_deljobs(char **);

struct cmd cmds[] = {
    //p0
    {"authors", cmd_authors, "authors [-n|-l]: Muestra los nombres y/o logins de los autores"},
    {"getpid", cmd_getpid, "getpid [-p] : Muestra el PID del shell o de su proceso padre"},
    {"chdir", cmd_chdir, "chdir [dir] : Cambia o muestra el directorio actual del shell"},
    {"getcwd", cmd_getcwd, "getcwd : Muestra el directorio actual del shell"},
    {"date", cmd_date, "date [-d|-t] : Muestra la fecha y/o la hora actual"},
    {"hour", cmd_date, "hour : Muestra la hora actual"},
    {"historic", cmd_historic, "historic [-clear|-count|-N|N]: Muestra o borra el historico de comandos\n-clear: borra el historico\n-count: dimension del historico\n-N: muestra los N ultimos\nN: repite el comando N"},
    {"open", cmd_open, "open [fich m1 m2...]: Abre el fichero fich y lo anade a la lista de ficheros abiertos del shell\nm1, m2... es el modo de apertura (or bit a bit de los siguientes):\ncr: O_CREAT\tap: O_APPEND\nex: O_EXCL\tro: O_RDONLY\nrw: O_RDWR\two: O_WRONLY\ntr: O_TRUNC"},
    {"close", cmd_close, "close [df] : Cierra el descriptor df y elmina el fichero de la lista de ficheros abiertos"},
    {"dup", cmd_dup, "dup [df] : Duplica el descriptor de fichero df y anade una nueva entrada a la lista ficheros abiertos"},
    {"listopen", cmd_listopen, "listopen [n]: Lista los ficheros abiertos (al menos n) del shell"},
    {"infosys", cmd_infosys, "infosys : Muestra informacion de la maquina donde corre el shell"},
    {"help", cmd_help, "help [cmd] : Muestra todos los comandos o ayuda específica de uno"},
    {"quit", cmd_exit, "quit : Termina la ejecucion del shell"},
    {"exit", cmd_exit, "exit : Termina la ejecucion del shell"},
    {"bye", cmd_exit, "bye : Termina la ejecucion del shell"},
    //p1
    {"create", cmd_create, "create [-f] [name]: Crea un directorio o un fichero (-f)"},
    {"setdirparams", cmd_setdirparams, "setdirparams [long|short][hid|nohid][lnk|nolnk][recb|reca|norec]: Establece parametros de los listados con dir\nlong|short: listado largo o corto\nhid|nohid: lista (o no) los ocultos\nlink|nolink: lista (o no) el destino de los enlaces simbolicos\nrecb|reca|norec: si el listado es recursivo antes(recb) o despues (reca)"},
    {"getdirparams", cmd_getdirparams, "getdirparams : Muestra los parametros configurados con 'setdirparams'"},
    {"dir", cmd_dir, "dir: Muestra información de ficheros y directorios. si [-d], lista el contenido de los directorios"},
    {"erase", cmd_erase, "erase: Elimina ficheros o directorios"},
    {"delrec", cmd_delrec, "delrec: Elimina un fichero o directorio de forma recursiva"},
    {"lseek", cmd_lseek, "lseek [df off ref]: Posiciona el offset en df en off. ref es la referencia:\nSEEK_SET: pricipio fichero\nSEEK_CUR: posicion actual\nSEEK_END: final del fichero"},
    {"writestr", cmd_writestr, "writestr [df] [str]: Escribe el string 'str' en el fichero descrito por 'df'"},
    //p2
    {"malloc", cmd_malloc, "malloc [-free] [n]: Asigna un bloque de memoria de tamano n con malloc\n-free: Desasigna un bloque de memoria de tamano n asignado con malloc"},
    {"mmap", cmd_mmap, "mmap [-free] fich prm: Mapea el fichero fich con permisos prm\n-free fich: Desmapea el ficherofich"},
    {"shared", cmd_shared, "shared [-free|-create|-delkey] cl [tam]: Asigna memoria compartida de clave cl\n-create cl tam: Asigna (creando) el bloque de memoria compartida de clave cl y tamano tam; si cl ya esta en uso devuelve un error\n-cl: Coloca el bloque de memoria compartida de clav cl (ya creado) en el espacio de direcciones del proceso\n-free cl: Desmapea el bloque de memoria compartida de clave cl\n-delkey cl: Elimina del sistema (sin desmapear) la clave de memoria cl"},
    {"free", cmd_free, "free addr: Desasigna el bloque de memoria en la direccion addr"},
    {"memfill", cmd_memfill, "memfill addr cont byte: Llena la memoria a partir de addr con byte"},
    {"memdump", cmd_memdump, "memdump addr cont: Vuelca en pantallas los contenidos (cont bytes) de la posicion de memoria addr"},
    {"mem", cmd_mem, "mem [-blocks|-funcs|-vars|-all|-pmap]: Muestra muestra detalles de la memoria del proceso\n-blocks: Los bloques de memoria asignados\n-funcs: Las direcciones de las funciones\n-vars: Las direcciones de las variables\n-all: Todo\n-pmap: Muestra la salida del comando pmap(o similar)"},
    {"readfile", cmd_readfile, "readfile fiche addr cont: Lee cont bytes desde fich a la direccion addr"},
    {"writefile", cmd_writefile, "writefile [-o] fiche addr cont: Escribe cont bytes desde la direccion addr a fich (-o sobreescribe)"},
    {"read", cmd_read, "read df addr cont: Transfiere cont bytes del fichero descrito por df a la dirección addr"},
    {"write", cmd_write, "write df addr cont: Transfiere cont bytes desde la adirección addr al fichero descrito por df"},
    {"recurse", cmd_recurse, "recurse [n]: Invoca a la funcion recursiva n veces"},
    //p3
    /*{"uid", cmd_uid, "uid [-get|-set] [-l] [id]: Accede a las credenciales del proceso que ejecuta el shell\n-get: Muestra las credenciales\n-set id: Establece la credencial al valor numerico id\n-set -l id: Establece la credencial a login id"},
    {"envvar", cmd_envvar, "envvar [-show|-change|-subs]: Muestra, cambia o sustituye variables de entorno\n-show var: Muestra el valor y las direcciones de la variable de entorno var\n-change [-a|-e|-p] var val: Cambia el valor de var a val\n-subs [-a|-e] var1 var2 val: Sustituye var1 por var2 con valor val\n\t-a indica acceso por tercer arg de main\n\t-e indica acceso por environ\n\t-p indica acceso por putenv"},
    {"showenv", cmd_showenv, "showenv : Muestra todas las variables de entorno"},
    {"fork", cmd_fork, "fork: El shell hace fork y queda en espera a que su hijo termine"},
    {"exec", cmd_exec, "exec VAR1 VAR2 ..prog args....[@pri]: Ejecuta, sin crear proceso, prog con argumentos en un entorno que contiene solo las variables VAR1, VAR2..."},
    {"jobs", cmd_jobs, "jobs: Lista los procesos en segundo plano"},
    {"deljobs", cmd_deljobs, "deljobs [-term][-sig]: Elimina los procesos de la lista procesos en sp\n-term: los terminados\n-sig: los terminados por senal"},*/
    {NULL, NULL, NULL}};