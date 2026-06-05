/*
 * ftp_client.c - Primitive TCP-based FTP Client
 * Compile: gcc ftp_client.c -o ftp_client
 * Run:     ./ftp_client <server_ip> <port>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <errno.h>

#define BUFFER_SIZE   4096
#define CMD_SIZE      256

/* ── helpers ─────────────────────────────────────────────────────────── */

static double elapsed_sec(struct timeval start, struct timeval end) {
    return (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
}

static int send_all(int sock, const char *buf, size_t n) {
    size_t sent = 0;
    while (sent < n) {
        ssize_t r = send(sock, buf + sent, n - sent, 0);
        if (r <= 0) return -1;
        sent += r;
    }
    return 0;
}

static int recv_all(int sock, char *buf, size_t n) {
    size_t got = 0;
    while (got < n) {
        ssize_t r = recv(sock, buf + got, n - got, 0);
        if (r <= 0) return -1;
        got += r;
    }
    return 0;
}

/* Send formatted command in a strict 256-byte frame to avoid TCP merging */
static void send_command(int sock, const char *cmd, const char *arg) {
    char cmd_buf[CMD_SIZE] = {0};
    if (arg) snprintf(cmd_buf, CMD_SIZE, "%s %s", cmd, arg);
    else snprintf(cmd_buf, CMD_SIZE, "%s", cmd);
    send_all(sock, cmd_buf, CMD_SIZE);
}

/* ── command implementations ─────────────────────────────────────────── */

static void do_list(int sock) {
    send_command(sock, "LIST", NULL);

    uint32_t net_sz;
    if (recv_all(sock, (char *)&net_sz, 4) < 0) return;
    uint32_t sz = ntohl(net_sz);

    char *listing = malloc(sz + 1);
    recv_all(sock, listing, sz);
    listing[sz] = '\0';

    printf("\n=== Server Directory ===\n%s========================\n\n", listing);
    free(listing);
}

static void do_download(int sock, const char *filename) {
    struct timeval t_start, t_end;
    send_command(sock, "DOWNLOAD", filename);

    uint32_t net_sz;
    if (recv_all(sock, (char *)&net_sz, 4) < 0) return;
    uint32_t filesize = ntohl(net_sz);

    if (filesize == 0xFFFFFFFF) {
        printf("[CLIENT] Server: file not found\n");
        return;
    }

    FILE *fp = fopen(filename, "wb");
    if (!fp) return;

    gettimeofday(&t_start, NULL);
    char buf[BUFFER_SIZE];
    uint32_t remaining = filesize;
    
    while (remaining > 0) {
        uint32_t want = (remaining < BUFFER_SIZE) ? remaining : BUFFER_SIZE;
        ssize_t got = recv(sock, buf, want, 0);
        if (got <= 0) break;
        fwrite(buf, 1, got, fp);
        remaining -= got;
    }
    fclose(fp);
    gettimeofday(&t_end, NULL);
    
    double secs = elapsed_sec(t_start, t_end);
    printf("[CLIENT] DOWNLOAD complete: '%s' | Time: %.6f seconds\n\n", filename, secs);
}

static void do_upload(int sock, const char *filename) {
    struct timeval t_start, t_end;
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        printf("[CLIENT] Cannot open local file '%s'\n", filename);
        return;
    }

    fseek(fp, 0, SEEK_END);
    long filesize = ftell(fp);
    rewind(fp);

    send_command(sock, "UPLOAD", filename);

    uint32_t net_sz = htonl((uint32_t)filesize);
    send_all(sock, (char*)&net_sz, 4);

    gettimeofday(&t_start, NULL);
    char buf[BUFFER_SIZE];
    size_t n;
    
    while ((n = fread(buf, 1, BUFFER_SIZE, fp)) > 0) {
        if (send_all(sock, buf, n) < 0) break;
    }
    fclose(fp);
    gettimeofday(&t_end, NULL);
    
    double secs = elapsed_sec(t_start, t_end);

    char ack[64] = {0};
    recv(sock, ack, sizeof(ack) - 1, 0);
    printf("[CLIENT] UPLOAD complete: '%s' | Time: %.6f seconds\n\n", filename, secs);
}

/* ── main ─────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <server_ip> <port>\n", argv[0]);
        exit(1);
    }

    const char *server_ip = argv[1];
    int port = atoi(argv[2]);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in srv_addr = {0};
    srv_addr.sin_family = AF_INET;
    srv_addr.sin_port = htons(port);
    inet_pton(AF_INET, server_ip, &srv_addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&srv_addr, sizeof(srv_addr)) < 0) {
        perror("connect"); exit(1);
    }

    printf("=== Connected to Server %s:%d ===\n\n", server_ip, port);

    char choice[8], filename[256];
    while (1) {
        printf("1. LIST\n2. DOWNLOAD\n3. UPLOAD\n4. QUIT\nChoice: ");
        if (!fgets(choice, sizeof(choice), stdin)) break;
        choice[strcspn(choice, "\r\n")] = '\0';

        if (strcmp(choice, "1") == 0) do_list(sock);
        else if (strcmp(choice, "2") == 0) {
            printf("File to download: ");
            fgets(filename, sizeof(filename), stdin);
            filename[strcspn(filename, "\r\n")] = '\0';
            do_download(sock, filename);
        }
        else if (strcmp(choice, "3") == 0) {
            printf("File to upload: ");
            fgets(filename, sizeof(filename), stdin);
            filename[strcspn(filename, "\r\n")] = '\0';
            do_upload(sock, filename);
        }
        else if (strcmp(choice, "4") == 0) {
            send_command(sock, "QUIT", NULL);
            break;
        }
    }
    close(sock);
    return 0;
}
