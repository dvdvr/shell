# Nombre del compilador
CC = gcc

# Opciones de compilación (avisos y depuración)
CFLAGS = -Wall -g

# Archivos objeto
OBJ = main.o p0.o p1.o p2.o cmds.o

# Ejecutable final
TARGET = p2

# Regla por defecto: compilar el ejecutable
$(TARGET): clean $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

# Compilar cada archivo .c en .o
main.o: main.c p0.h p1.h p2.h
	$(CC) $(CFLAGS) -c main.c

p0.o: p0.c p0.h cmds.h
	$(CC) $(CFLAGS) -c p0.c

p1.o: p1.c p1.h cmds.h
	$(CC) $(CFLAGS) -c p1.c

p2.o: p2.c p2.h cmds.h
	$(CC) $(CFLAGS) -c p2.c

cmds.o: cmds.c cmds.h
	$(CC) $(CFLAGS) -c cmds.c

# Limpiar archivos intermedios
clean:
	rm -f $(OBJ) $(TARGET)
