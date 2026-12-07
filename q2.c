
#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <ctype.h>

#define MAX_ARCHIVOS 100
#define MAX_NOMBRE 256

void listar(const char *busqueda,
            char archivos[MAX_ARCHIVOS][MAX_NOMBRE],
            int *contador)
{
    DIR *directorio;
    struct dirent *archivo;

    *contador = 0;

    directorio = opendir("/mnt/raid0/terminal");

    if (directorio == NULL)
        return;

    printf("\033[2J\033[H");

    printf("Buscar archivo: %s\n\n", busqueda);

    while ((archivo = readdir(directorio)) != NULL)
    {
        if (archivo->d_name[0] == '.')
            continue;

        if (strstr(archivo->d_name, busqueda) != NULL)
        {
            if (*contador >= MAX_ARCHIVOS)
                break;

            snprintf(archivos[*contador],
                     MAX_NOMBRE, "%s", archivo->d_name);

            printf("%d - %s\n",
                   *contador + 1,
                   archivos[*contador]);

            (*contador)++;
        }
    }

    if (*contador == 0)
        printf("Sin coincidencias.\n");

    closedir(directorio);

    printf("\nEscriba para buscar | ENTER para seleccionar");
    fflush(stdout);
}

int main(void)
{
    struct termios original, nuevo;

    char archivos[MAX_ARCHIVOS][MAX_NOMBRE];
    char busqueda[MAX_NOMBRE] = "";
    char ruta[512];

    int contador = 0;
    int opcion;
    int tecla;
    int longitud = 0;

    tcgetattr(STDIN_FILENO, &original);

    nuevo = original;
    nuevo.c_lflag &= ~(ICANON | ECHO);

    nuevo.c_cc[VMIN] = 1;
    nuevo.c_cc[VTIME] = 0;

    tcsetattr(STDIN_FILENO, TCSANOW, &nuevo);

    listar(busqueda, archivos, &contador);

    while ((tecla = getchar()) != '\n' && tecla != EOF)
    {
        if (tecla == 127 || tecla == 8)
        {
            if (longitud > 0)
            {
                longitud--;
                busqueda[longitud] = '\0';
            }
        }
        else if (isprint((unsigned char)tecla))
        {
            if (longitud < MAX_NOMBRE - 1)
            {
                busqueda[longitud++] = tecla;
                busqueda[longitud] = '\0';
            }
        }

        listar(busqueda, archivos, &contador);
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &original);

    printf("\n\nSeleccione un archivo: ");

    if (scanf("%d", &opcion) != 1)
    {
        printf("Opción inválida.\n");
        return 1;
    }

    if (opcion < 1 || opcion > contador)
    {
        printf("Opción inválida.\n");
        return 1;
    }

    snprintf(ruta, sizeof(ruta),
             "/mnt/raid0/terminal/%s",
             archivos[opcion - 1]);

    FILE *f = fopen(ruta, "r");

    if (f == NULL)
    {
        printf("No se pudo abrir el archivo.\n");
        return 1;
    }

    printf("\nSeleccionó: %s\n\n",
           archivos[opcion - 1]);

    int c;

    while ((c = fgetc(f)) != EOF)
        putchar(c);

    fclose(f);

    return 0;
}

