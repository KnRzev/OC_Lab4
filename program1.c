#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

float sin_integral(float a, float b, float e);
float area(float a, float b);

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

int main(void)
{
    implementation_t implementation = {
        .sin_integral = sin_integral,
        .area = area
    };
    return run_commands(&implementation, NULL);
}
