#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>


int main(int argc, char **argv)
{
    if (argc < 3 || strcmp(argv[1], "--help") == 0) {
        fprintf(stderr,
                "Usage: %s file {r<length>|R<length>|w<string>|s<offset>}...\n",
                argv[0]);
        exit(EXIT_FAILURE);
    }

    int fd = open(argv[1], O_RDWR | O_CREAT, S_IRUSR | S_IWUSR | S_IRGRP |
            S_IWGRP | S_IROTH | S_IWOTH);
    if (fd == -1) {
        perror("open");
        goto clean_fail;
    }

    size_t len;
    bool range;
    char *buf;
    ssize_t num_read, num_written;
    off_t offset;
    for (int ap = 2; ap < argc; ap++) {
        switch (argv[ap][0]) {
            case 'r': // Display bytes as text.
            case 'R': // Display bytes as hex.
                errno = 0;
                len = strtoul(&argv[ap][1], NULL, 0);
                range = errno == ERANGE;
                if (range) {
                    printf("Range error.\n");
                }

                buf = malloc(len);
                if (buf == NULL) {
                    fprintf(stderr, "Failed to allocate buf of length: %zu",
                            len);
                    goto clean_fail;
                }

                num_read = read(fd, buf, len);
                if (num_read == -1) {
                    perror("read");
                    goto clean_fail;
                }

                if (num_read == 0) {
                    printf("%s: end-of-file\n", argv[ap]);
                } else {
                    printf("%s: ", argv[ap]);
                    for (long j = 0; j < num_read; j++) {
                        if (argv[ap][0] == 'r') {
                            printf("%c", isprint(buf[j]) ? buf[j] : '?');
                        } else {
                            printf("%02x ", buf[j]);
                        }
                    }
                    printf("\n");
                }

                free(buf);
                break;

            case 'w':
                num_written = write(fd, &argv[ap][1], strlen(&argv[ap][1]));
                if (num_written == -1) {
                    perror("write");
                    goto clean_fail;
                }

                printf("%s: wrote %zd bytes\n", argv[ap], num_written);
                break;

            case 's':
                offset = strtol(&argv[ap][1], NULL, 0);
                if (lseek(fd, offset, SEEK_SET) == -1) {
                    perror("lseek");
                    goto clean_fail;
                }
                printf("%s: seek succeeded\n", argv[ap]);
                break;

            default:
                fprintf(stderr, "Argument must start with [rRws]: %s\n",
                        argv[ap]);
                goto clean_fail;
        }
    }

    goto cleanup;

clean_fail:
    close(fd);
    exit(EXIT_FAILURE);

cleanup:
    close(fd);
    return EXIT_SUCCESS;
}
