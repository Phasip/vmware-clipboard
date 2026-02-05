/*
 * vmware-clipboard.c
 *
 * Minimal clipboard tool for VMware guests to set host clipboard data.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

#include "copyPasteCompat.h"

/*
 * read stdin into a dynamically allocated buffer, returning the buffer and its length.
 * buffer is NOT null-terminated, and may contain binary data.
 */
char* read_stdin(size_t *out_len) {
    size_t size = 0;
    size_t capacity = 4096;
    char *buffer = malloc(capacity);
    if (!buffer) {
        fprintf(stderr, "Failed to allocate buffer for stdin\n");
        exit(EXIT_FAILURE);
    }
    ssize_t bytes_read;

    while ((bytes_read = read(STDIN_FILENO, buffer + size, capacity - size)) > 0) {
        size += bytes_read;

        if (size >= capacity) {
            capacity *= 2;
            char *new_buffer = realloc(buffer, capacity);
            if (!new_buffer) {
                fprintf(stderr, "Failed to allocate buffer for stdin\n");
                exit(EXIT_FAILURE);
            }
            buffer = new_buffer;
        }
    }

    *out_len = size;
    return buffer;
}

void send_clipboard_data(const char *data, int32 length) {
    uint32 i;
    const uint32 *ptr;
    uint32 num_pieces;

    CopyPaste_SetSelLength(length);

    num_pieces = (length + 3) / 4;
    ptr = (const uint32 *)data;

    for (i = 0; i < num_pieces; i++) {
        uint32 piece;

        /* Handle partial last piece */
        if (i == num_pieces - 1 && (length % 4) != 0) {
            piece = 0;
            memcpy(&piece, data + i * 4, length % 4);
        } else {
            piece = ptr[i];
        }

        CopyPaste_SetNextPiece(piece);
    }
}

char* receive_host_clipboard(int32 length) {
    char *buffer;

    if (length <= 0) {
        fprintf(stderr, "receive_host_clipboard: length must be > 0\n");
        exit(EXIT_FAILURE);
    }

    buffer = malloc((size_t)length);
    if (!buffer) {
        fprintf(stderr, "Failed to allocate buffer\n");
        exit(EXIT_FAILURE);
    }

    CopyPaste_GetHostSelection(length, buffer);
    return buffer;
}

int main(int argc, char *argv[]) {
    char *clipboard_text = NULL;
    char *stdin_buffer = NULL;
    int32 clipboard_len = 0;
    size_t stdin_len = 0;
    int32 host_clipboard_len;
    int i;
    int success = 0;
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [text-to-set]\n", argv[0]);
        return 1;
    }
    if (argc < 2) {
        stdin_buffer = read_stdin(&stdin_len);
        if (stdin_len > (size_t)UINT32_MAX) {
            fprintf(stderr, "Clipboard too large (%zu bytes); max is %lu bytes\n",
                    stdin_len, (unsigned long)UINT32_MAX);
            return 1;
        }
        clipboard_text = stdin_buffer;
        clipboard_len = (int32)stdin_len;
    } else {
        clipboard_text = argv[1];
        clipboard_len = strlen(argv[1]);
    }

    if (clipboard_len == 0) {
        fprintf(stderr, "This tool cannot clear the clipboard, set some random data instead\n");
        return 1;
    }
    

    printf("Setting host clipboard to: ");
    fwrite(clipboard_text, 1, clipboard_len, stdout);
    printf("\n");

    for (i = 0; i < 1024; i++) {
        if (i != 0) {
            usleep(100000);
        }

        send_clipboard_data(clipboard_text, clipboard_len);
        host_clipboard_len = CopyPaste_GetHostSelectionLen();

        if (host_clipboard_len < 0) {
            continue;
        }

        char *host_data = receive_host_clipboard(host_clipboard_len);
        if (!host_data) {
            continue;
        }

        printf("Received from host: ");
        fwrite(host_data, 1, (size_t)host_clipboard_len, stdout);
        printf("\n");

        success = (host_clipboard_len == (int32)clipboard_len &&
                   memcmp(host_data, clipboard_text, (size_t)host_clipboard_len) == 0);
        free(host_data);
        if (!success) {
            printf("Mismatch - host has different data, retrying...\n");
            continue;
        }
        break;
    }

    if (success) {
        printf("Success! Host clipboard matches.\n");
    } else {
        printf("Failed to set Host clipboard\n");
    }

    if (stdin_buffer) {
        free(stdin_buffer);
    }


    return success ? 0 : 1;
}
