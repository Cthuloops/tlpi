#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
#include <unistd.h>


void print_help(const char *prog_name);
bool filled_with_zeros(const char *buf, size_t read);


int main(int argc, char **argv)
{
    int return_status = EXIT_FAILURE;

    if (argc != 3) {
        print_help(argv[0]);
        goto out;
    }

    struct stat st;

    if (stat(argv[1], &st) == -1) {
        perror("stat");
        goto out;
    }

    if (!(S_ISREG(st.st_mode))) {
        fprintf(stderr, "%s only accepts regular files.\n", argv[0]);
        goto out;
    }

    int in_flags = O_RDONLY;
    int out_flags = O_WRONLY | O_CREAT | O_TRUNC;
    mode_t out_mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH;

    int in_fd = open(argv[1], in_flags);
    if (in_fd == -1) {
        perror("open in_file");
        goto out;
    }

    int out_fd = open(argv[2], out_flags, out_mode);
    if (out_fd == -1) {
        perror("open out_file");
        goto out_close;
    }

    char buf[BUFSIZ];

    ssize_t num_read;
    ssize_t total_written;
    ssize_t num_write;

    while ((num_read = read(in_fd, buf, sizeof(buf))) > 0) {

        if (filled_with_zeros(buf, num_read)) {
            lseek(out_fd, num_read, SEEK_CUR);
            continue;
        }

        total_written = 0;

        while (total_written < num_read) {
            num_write = write(out_fd, buf + total_written,
                    num_read - total_written);

            if (num_write == -1) {
                perror("write");
                goto out_close;
            }

            total_written += num_write;
        }

    }

    if (num_read == -1) {
        perror("read");
        goto out_close;
    }

    return_status = EXIT_SUCCESS;


out_close:
    if (in_fd != -1) {
        if (close(in_fd) == -1) {
            perror("close in_file");
        }
    }

    if (out_fd != -1) {
        if (close(out_fd) == -1) {
            perror("close out_file");
        }
    }


out:
    return return_status;
}


void print_help(const char *prog_name)
{
    fprintf(stderr,
            "Usage: %s <in_file> <out_file>\n", prog_name);
}


bool filled_with_zeros(const char *buf, size_t read)
{
    for (size_t i = 0; i < read; i++) {
        if (buf[i] != '\0') {
            return false;
        }
    }
    return true;
}
