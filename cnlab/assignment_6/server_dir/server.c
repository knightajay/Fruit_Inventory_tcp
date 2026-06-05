/*
 * ftp_server.c - Primitive TCP-based FTP Server
 * Compile: gcc ftp_server.c -o ftp_server
 * Run:     ./ftp_server <port>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <dirent.h>
#include <errno.h>

#define BUFFER_SIZE   4096
#define CMD_SIZE      256

/* ── helpers ─────────────────────────────────────────────────────────── */

/* Elapsed wall-clock seconds from start to end using gettimeofday */
static double elapsed_sec(struct timeval start, struct timeval end) {
    return (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
}

/* Send exactly n bytes */
static int send_all(int sock, const char *buf, size_t n) {
    size_t sent = 0;
    while (sent < n) {
        ssize_t r = send(sock, buf + sent, n - sent, 0);
        if (r <= 0) return -1;
        sent += r;
    }
    return 0;
}

/* Receive exactly n bytes */
static int recv_all(int sock, char *buf, size_t n) {
    size_t got = 0;
    while (got < n) {
        ssize_t r = recv(sock, buf + got, n - got, 0);
        if (r <= 0) return -1;
        got += r;
    }
    return 0;
}

/* ── command handlers ─────────────────────────────────────────────────── */

static void handle_list(int client_fd) {
    DIR *d = opendir(".");
    char listing[BUFFER_SIZE * 4] = {0};
    
    if (!d) {
        strcpy(listing, "ERROR Cannot open directory\n");
    } else {
        struct dirent *entry;
        while ((entry = readdir(d)) != NULL) {
            if (entry->d_name[0] == '.') continue;
            struct stat st;
            if (stat(entry->d_name, &st) == 0) {
                char line[512];
                snprintf(line, sizeof(line), "%-40s  %10ld bytes\n", entry->d_name, (long)st.st_size);
                strncat(listing, line, sizeof(listing) - strlen(listing) - 1);
            }
        }
        closedir(d);
    }

    if (listing[0] == '\0') strcpy(listing, "(empty directory)\n");

    uint32_t sz = htonl((uint32_t)strlen(listing));
    send_all(client_fd, (char*)&sz, 4);
    send_all(client_fd, listing, strlen(listing));
    printf("[SERVER] LIST served.\n");
}

static void handle_download(int client_fd, const char *filename) {
    struct timeval t_start, t_end;
    printf("[SERVER] DOWNLOAD request for '%s'\n", filename);

    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        uint32_t err = htonl(0xFFFFFFFF);
        send_all(client_fd, (char*)&err, 4);
        printf("[SERVER] File not found: %s\n", filename);
        return;
    }

    fseek(fp, 0, SEEK_END);
    long filesize = ftell(fp);
    rewind(fp);

    uint32_t sz = htonl((uint32_t)filesize);
    send_all(client_fd, (char*)&sz, 4);

    gettimeofday(&t_start, NULL);
    char buf[BUFFER_SIZE];
    long total = 0;
    size_t n;
    
    while ((n = fread(buf, 1, BUFFER_SIZE, fp)) > 0) {
        if (send_all(client_fd, buf, n) < 0) break;
        total += n;
    }
    fclose(fp);
    gettimeofday(&t_end, NULL);
    
    double secs = elapsed_sec(t_start, t_end);
    printf("[SERVER] DOWNLOAD complete: '%s' | %ld bytes | Time: %.6f seconds\n", filename, total, secs);
}

static void handle_upload(int client_fd, const char *filename) {
    struct timeval t_start, t_end;
    printf("[SERVER] UPLOAD request for '%s'\n", filename);

    uint32_t net_sz;
    if (recv_all(client_fd, (char*)&net_sz, 4) < 0) return;
    uint32_t filesize = ntohl(net_sz);

    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        printf("[SERVER] Cannot create file.\n");
        return;
    }

    gettimeofday(&t_start, NULL);
    char buf[BUFFER_SIZE];
    uint32_t remaining = filesize;
    
    while (remaining > 0) {
        uint32_t want = (remaining < BUFFER_SIZE) ? remaining : BUFFER_SIZE;
        ssize_t got = recv(client_fd, buf, want, 0);
        if (got <= 0) break;
        fwrite(buf, 1, got, fp);
        remaining -= got;
    }
    fclose(fp);
    gettimeofday(&t_end, NULL);
    
    double secs = elapsed_sec(t_start, t_end);
    uint32_t received = filesize - remaining;

    char ack[64];
    snprintf(ack, sizeof(ack), "OK %u", received);
    send(client_fd, ack, strlen(ack) + 1, 0);

    printf("[SERVER] UPLOAD complete: '%s' | %u bytes | Time: %.6f seconds\n", filename, received, secs);
}

/* ── main ─────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(1);
    }

    int port = atoi(argv[1]);
    int srv_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(srv_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in srv_addr = {0};
    srv_addr.sin_family = AF_INET;
    srv_addr.sin_addr.s_addr = INADDR_ANY;
    srv_addr.sin_port = htons(port);

    if (bind(srv_fd, (struct sockaddr *)&srv_addr, sizeof(srv_addr)) < 0) {
        perror("bind"); exit(1);
    }
    listen(srv_fd, 5);
    
    printf("=== TCP FTP Server Listening on Port %d ===\n\n", port);

    while (1) {
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof(cli_addr);
        int cli_fd = accept(srv_fd, (struct sockaddr *)&cli_addr, &cli_len);
        if (cli_fd < 0) continue;

        printf("[SERVER] Client connected from %s:%d\n", inet_ntoa(cli_addr.sin_addr), ntohs(cli_addr.sin_port));

        while (1) {
            char cmd_buf[CMD_SIZE] = {0};
            if (recv_all(cli_fd, cmd_buf, CMD_SIZE) < 0) break;

            char cmd[32] = {0}, filename[224] = {0};
            sscanf(cmd_buf, "%31s %223s", cmd, filename);

            if (strcmp(cmd, "LIST") == 0) handle_list(cli_fd);
            else if (strcmp(cmd, "DOWNLOAD") == 0) handle_download(cli_fd, filename);
            else if (strcmp(cmd, "UPLOAD") == 0) handle_upload(cli_fd, filename);
            else if (strcmp(cmd, "QUIT") == 0) break;
        }
        printf("[SERVER] Client disconnected\n\n");
        close(cli_fd);
    }
    close(srv_fd);
    return 0;
}
