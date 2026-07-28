# Simple Shell
> Proyecto académico desarrollado para la asignatura de Sistemas Operativos, del grado de Ingeniería Informática de la UDC.

Una implementación básica de una shell en C que permite ejecutar comandos del sistema.

## Descripción

Este proyecto implementa una shell simple que puede:
- Ejecutar comandos del sistema
- Manejar rutas y argumentos
- Gestionar procesos hijos
- Interpretar comandos básicos

## Archivos del Proyecto

- `main.c` - Punto de entrada del programa
- `cmds.c` / `cmds.h` - Implementación y declaraciones de comandos
- `p0.c` / `p0.h` - Funciones de la práctica 0
- `p1.c` / `p1.h` - Funciones de la práctica 1
- `p2.c` / `p2.h` - Funciones de la práctica 2
- `Makefile` - Configuración de compilación

## Compilación
```bash
make
```

## Uso
```bash
./shell
```

Una vez ejecutado, puedes ingresar comandos como:
```
$ ls -la
$ cd directorio
$ exit
```

## Requisitos

- GCC (GNU Compiler Collection)
- Make
- Sistema operativo Unix/Linux

## Autor

David Vázquez Regueira

## Licencia

MIT License

Copyright (c) 2024 David Vázquez Regueira

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
