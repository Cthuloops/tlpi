#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef BUF_SIZE
#define BUF_SIZE 4096
#endif


int main(int argc, char **argv)
{
    if (argc != 3 || strcmp(argv[1], "--help") == 0) {
        fprintf(stderr, "%s old-file new-file\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    errno = 0;
    int old_file = open(argv[1], O_RDONLY);
    if (old_file == -1) {
        perror("Open old_file");
        exit(EXIT_FAILURE);
    }

    int open_flags = O_CREAT | O_WRONLY | O_TRUNC;
    mode_t file_perms = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH |
                        S_IWOTH; // rw-rw-rw-

    errno = 0;
    int new_file = open(argv[2], open_flags, file_perms);
    if (new_file == -1) {
        perror("Open new_file");
        exit(EXIT_FAILURE);
    }

    ssize_t num_read;
    char buf[BUF_SIZE] = { 0 };
    errno = 0;
    while((num_read = read(old_file, buf, BUF_SIZE)) > 0) {
        if (write(new_file, buf, num_read) != num_read) {
            fprintf(stderr, "Write new_file returned error or a partial write"
                            "occurred.\n");
            exit(EXIT_FAILURE);
        }
    }

    if (num_read == -1) {
        perror("Read old_file");
        exit(EXIT_FAILURE);
    }

    errno = 0;
    if (close(old_file) == -1) {
        perror("Close old_file");
        exit(EXIT_FAILURE);
    }

    errno = 0;
    if (close(new_file) == -1) {
        perror("Close new_file");
        exit(EXIT_FAILURE);
    }

    return EXIT_SUCCESS;
}
