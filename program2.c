#define _POSIX_C_SOURCE 200809L

#include <dlfcn.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef float (*sin_integral_fn)(float a, float b, float e);
typedef float (*area_fn)(float a, float b);

typedef struct {
    sin_integral_fn sin_integral;
    area_fn area;
} implementation_t;

static const char separators[] = " \t\r\n\v\f";

static int read_arguments(float *arguments, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        char *token = strtok(NULL, separators);
        if (token == NULL) {
            return 0;
        }

        char *end;
        errno = 0;
        float value = strtof(token, &end);
        if (end == token || *end != '\0' || !isfinite(value) ||
            (errno == ERANGE && value == 0.0f)) {
            return 0;
        }
        arguments[i] = value;
    }
    return strtok(NULL, separators) == NULL;
}

static int run_commands(implementation_t *implementation,
                        void (*switch_implementation)(implementation_t *))
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;

    while ((length = getline(&line, &capacity, stdin)) != -1) {
        if (memchr(line, '\0', (size_t)length) != NULL) {
            fprintf(stderr, "Invalid command\n");
            continue;
        }
        char *command = strtok(line, separators);
        if (command == NULL) {
            continue;
        }
        if (strcmp(command, "0") == 0) {
            if (strtok(NULL, separators) != NULL) {
                fprintf(stderr, "Usage: 0\n");
            } else if (switch_implementation == NULL) {
                fprintf(stderr, "Switching is available in program2\n");
            } else {
                switch_implementation(implementation);
            }
            continue;
        }

        float arguments[3];
        float result;
        if (strcmp(command, "1") == 0) {
            if (!read_arguments(arguments, 3)) {
                fprintf(stderr, "Usage: 1 a b e\n");
                continue;
            }
            result = implementation->sin_integral(arguments[0], arguments[1],
                                                  arguments[2]);
        } else if (strcmp(command, "2") == 0) {
            if (!read_arguments(arguments, 2)) {
                fprintf(stderr, "Usage: 2 a b\n");
                continue;
            }
            result = implementation->area(arguments[0], arguments[1]);
        } else {
            fprintf(stderr, "Unknown command: %s\n", command);
            continue;
        }

        if (isfinite(result)) {
            printf("%.9g\n", (double)result);
        } else {
            fprintf(stderr, "Cannot calculate result for these arguments\n");
        }
    }

    int failed = !feof(stdin);
    if (failed) {
        perror("Cannot read command");
    }
    free(line);
    return failed;
}

static const char *const library_paths[] = {
    "./librectangles.so",
    "./libtrapezoids.so"
};
static void *library_handle;
static int library_index;

static void *load_symbol(void *handle, const char *name)
{
    dlerror();
    void *symbol = dlsym(handle, name);
    const char *error = dlerror();
    if (error != NULL) {
        fprintf(stderr, "%s\n", error);
        return NULL;
    }
    if (symbol == NULL) {
        fprintf(stderr, "Cannot call symbol: %s\n", name);
    }
    return symbol;
}

static int close_library(void *handle)
{
    if (dlclose(handle) != 0) {
        fprintf(stderr, "Cannot close library: %s\n", dlerror());
        return -1;
    }
    return 0;
}

static int load_library(int index, implementation_t *implementation)
{
    void *handle = dlopen(library_paths[index], RTLD_NOW | RTLD_LOCAL);
    if (handle == NULL) {
        fprintf(stderr, "%s\n", dlerror());
        return -1;
    }

    sin_integral_fn sin_integral = (sin_integral_fn)load_symbol(handle, "sin_integral");
    area_fn area = (area_fn)load_symbol(handle, "area");
    if (sin_integral == NULL || area == NULL) {
        close_library(handle);
        return -1;
    }
    if (library_handle != NULL && close_library(library_handle) == -1) {
        close_library(handle);
        return -1;
    }

    library_handle = handle;
    library_index = index;
    *implementation = (implementation_t){sin_integral, area};
    return 0;
}

static void switch_library(implementation_t *implementation)
{
    int next_index = 1 - library_index;
    if (load_library(next_index, implementation) == 0) {
        printf("Implementation %d\n", library_index + 1);
    }
}

int main(void)
{
    implementation_t implementation;
    if (load_library(0, &implementation) == -1) {
        return 1;
    }

    int failed = run_commands(&implementation, switch_library);
    if (close_library(library_handle) == -1) {
        failed = 1;
    }
    return failed;
}
