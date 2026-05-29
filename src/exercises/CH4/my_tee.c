#include <fcntl.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>


void print_help(const char *prog_name);


int main(int argc, char **argv)
{
    int return_status = EXIT_FAILURE;


    if (argc < 2 || argc > 3) {
        print_help(argv[0]);
        goto out;
    }


    static struct option long_opts[] = {
        { "append", no_argument, NULL, 'a' },
        { "help", no_argument, NULL, 'h' },
        { NULL, 0, NULL, 0 }
    };


    int open_flags = O_WRONLY | O_CREAT;
    mode_t mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH;


    int opt;
    while ((opt = getopt_long(argc, argv, "ah", long_opts, NULL)) != -1) {
        switch (opt) {
            case 'a':
                open_flags |= O_APPEND;
                break;

            case 'h':
                print_help(argv[0]);
                goto out;

            case '?':
                goto out;

            default:
                fprintf(stderr, "getopt_long broke somehow");
                goto out;
        }
    }


    if ((open_flags & O_APPEND) == 0) {
        open_flags |= O_TRUNC;
    }


    if (optind >= argc) {
        print_help(argv[0]);
        goto out;
    }


    int fd = open(argv[optind], open_flags, mode);
    if (fd == -1) {
        perror("open");
        goto out_close;
    }


    ssize_t num_read;
    char buf[BUFSIZ];

    ssize_t total_write_stdout;
    ssize_t num_write_stdout;

    ssize_t total_write_fd;
    ssize_t num_write_fd;

    while ((num_read = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
        total_write_stdout = 0;
        total_write_fd = 0;

        while (total_write_stdout < num_read) {
            num_write_stdout = write(STDOUT_FILENO, buf + total_write_stdout,
                    num_read - total_write_stdout);

            if (num_write_stdout == -1) {
                perror("write stdout");
                goto out_close;
            }

            total_write_stdout += num_write_stdout;
        }

        while (total_write_fd < num_read) {
            num_write_fd = write(fd, buf + total_write_fd,
                    num_read - total_write_fd);

            if (num_write_fd == -1) {
                perror("write fd");
                goto out_close;
            }

            total_write_fd += num_write_fd;
        }

    }

    if (num_read == -1) {
        perror("read");
        goto out_close;
    }


    return_status = EXIT_SUCCESS;

out_close:
    if (fd != -1) {
        if (close(fd) == -1) {
            perror("close");
        }
    }

out:
    return return_status;
}


void print_help(const char *prog_name)
{
    fprintf(stderr,
            "Usage: %s [OPTIONS] FILE\n"
            "\nOptions:\n"
            "  -a, --append Append to FILE\n"
            "  -h, --help   Print help\n",
            prog_name);
}
