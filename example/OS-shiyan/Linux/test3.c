#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void trim_line(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s file1 file2\n", argv[0]);
        return 1;
    }

    FILE *fp1 = fopen(argv[1], "r");
    if (fp1 == NULL) {
        perror(argv[1]);
        return 1;
    }

    FILE *fp2 = fopen(argv[2], "r");
    if (fp2 == NULL) {
        perror(argv[2]);
        fclose(fp1);
        return 1;
    }

    char *line1 = NULL;
    char *line2 = NULL;
    size_t cap1 = 0;
    size_t cap2 = 0;
    size_t line_no = 0;
    ssize_t n1, n2;

    while (1) {
        n1 = getline(&line1, &cap1, fp1);
        n2 = getline(&line2, &cap2, fp2);

        if (n1 == -1 && n2 == -1) {
            break;
        }

        line_no++;

        if (n1 >= 0) {
            trim_line(line1);
        }

        if (n2 >= 0) {
            trim_line(line2);
        }

        if (n1 < 0 || n2 < 0 ||
            strcmp(line1, line2) != 0) {
            printf("%zu  ", line_no);

            if (n1 >= 0 && n2 >= 0) {
                printf("%-30s %s\n", line1, line2);
            } else if (n1 >= 0) {
                printf("%s\n", line1);
            } else {
                printf("%s\n", line2);
            }
        }
    }

    free(line1);
    free(line2);
    fclose(fp1);
    fclose(fp2);

    return 0;
}