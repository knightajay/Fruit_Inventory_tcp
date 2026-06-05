#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <signal.h>

#define PORT 8080

int sock = 0;

// Handler function as provided in the hint
void handler(int sig) {
    if (sig == SIGINT) {
        printf("\nCtrl+C was pressed\n");
        if (sock > 0) {
            close(sock); // Clean up socket before exiting
        }
        exit(0);
    }
}

int main() {
    struct sockaddr_in serv_addr;
    int received_value;

    // Register the signal handler
    signal(SIGINT, handler);

    // 1. Create Socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("\n Socket creation error \n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    // 2. Convert IPv4 addresses from text to binary form
    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        printf("\nInvalid address / Address not supported \n");
        return -1;
    }

    // 3. Connect to the server
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("\nConnection Failed \n");
        return -1;
    }

    printf("Connected to server. Waiting for values...\n");

    // 4. Continuously read incoming integers
    while (1) {
        int bytes_read = read(sock, &received_value, sizeof(received_value));
        
        if (bytes_read > 0) {
            // Convert back from network byte order to host integer
            int host_val = ntohl(received_value);
            printf("Received value from server: %d\n", host_val);
        } else if (bytes_read == 0) {
            printf("\nServer disconnected.\n");
            break;
        } else {
            perror("Read error");
            break;
        }
    }

    close(sock);
    return 0;
}
