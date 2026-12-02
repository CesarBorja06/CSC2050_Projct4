#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    char *input_file;
    char *end;
    long max_processes;

    if (argc != 3) {
        printf("Need 3 arguments");
        return 1;
    }

    input_file = argv[1];
    max_processes = strtol(argv[2], &end, 10);

    if (end == argv[2] || *end != '\0' ||max_processes < 1) {
        printf("Maximum processes must be a positive integer.\n");
        return 1;
    }

        FILE *file;
    char line[4096];
    char *output_file;
    char *url;
    char *seconds;
    char *current;
    pid_t child;
    long running = 0;
    long line_number = 0;

    file = fopen(input_file, "r");
    if (file == NULL) {
        printf("Could not open %s\n", input_file);
        return 1;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
	line_number++;
        current = line;
        output_file = line;
        url = NULL;
        seconds = NULL;

        while (*current != '\0' && *current != '\n' && *current != '\r') {
            if (*current == ' ') {
                *current = '\0';

                if (url == NULL) {
                    url = current + 1;
                } else {
                    seconds = current + 1;
                }
            }

            current++;
        }

        *current = '\0';

        if (url != NULL) {
            if (running == max_processes) {
                if (wait(NULL) == -1) {
                    printf("Could not wait for a download process.\n");
                    fclose(file);
                    return 1;
                }

                running--;
            }

            child = fork();

            if (child == 0) {
		close(fileno(file));
                if (seconds != NULL) {
                    execlp("curl", "curl", "-m", seconds, "-o",
                           output_file, "-s", "--", url, (char *)NULL);
                } else {
                    execlp("curl", "curl", "-o", output_file,
                           "-s", "--", url, (char *)NULL);
                }

                perror("curl");
                _exit(1);
            }

            if (child < 0) {
                printf("Could not start a download process.\n");
                fclose(file);

                while (running > 0 && wait(NULL) > 0) {
                    running--;
                }

                return 1;
            }
	     printf("process %ld processing line #%ld\n",(long)child, line_number); fflush(stdout);

            running++;
        }
    }

    fclose(file);

    while (running > 0) {
        if (wait(NULL) == -1) {
            printf("Could not wait for a download process.\n");
            return 1;
        }

        running--;
    }


    return 0;
}
