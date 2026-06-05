#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/time.h>

#define SERVER_IP "10.0.0.2" // Change this to your Server's Mininet IP
#define PORT 8080
#define BUFFER_SIZE 1024

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    int seq_num = 1;

    // Create UDP socket
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    // Set a timeout for recvfrom() to detect packet loss gracefully (2 seconds)
    struct timeval tv;
    tv.tv_sec = 2;
    tv.tv_usec = 0;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    printf("Scientific UDP Client started.\n");
    printf("Enter operations like: '+ 5 10', 'sin 3.14 0', 'inv 5 0'\n");
    printf("Type 'exit' to quit.\n\n");

    while (1) {
        char input[BUFFER_SIZE];
        printf("client> ");
        fgets(input, BUFFER_SIZE, stdin);
        
        if (strncmp(input, "exit", 4) == 0) break;

        // Strip newline character
        input[strcspn(input, "\n")] = 0;

        // Format request with Sequence Number
        char request[BUFFER_SIZE + 32]; // Added 32 extra bytes for the integer and space
snprintf(request, sizeof(request), "%d %s", seq_num, input);

        // Send to server
        sendto(sockfd, (const char *)request, strlen(request), MSG_CONFIRM, 
              (const struct sockaddr *) &server_addr, sizeof(server_addr));
        // Wait for response
        socklen_t addr_len = sizeof(server_addr);
        int n = recvfrom(sockfd, (char *)buffer, BUFFER_SIZE, 0, 
                        (struct sockaddr *) &server_addr, &addr_len);

        if (n < 0) {
            // Because of SO_RCVTIMEO, a negative return means a timeout occurred.
            printf("[WARNING] Timeout! Packet loss detected for Sequence #%d\n", seq_num);
        } else {
            buffer[n] = '\0';
            int recv_seq;
            char status[20];
            double result;
            
            sscanf(buffer, "%d %s %lf", &recv_seq, status, &result);
            if (recv_seq == seq_num) {
                printf("Server Response: %s = %.4lf\n", status, result);
            } else {
                printf("Received out-of-order packet. Expected %d, got %d\n", seq_num, recv_seq);
            }
        }
        seq_num++; // Increment sequence for next transaction
    }

    close(sockfd);
    return 0;
}
