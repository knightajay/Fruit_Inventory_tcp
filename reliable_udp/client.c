#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <errno.h>

#define SERVER_IP "127.0.0.1"
#define PORT 8888
#define BUFFER_SIZE 1024
#define TIMEOUT_SEC 2
#define MAX_RETRIES 3

// Packet structure
typedef struct {
    int seq_num;
    char data[BUFFER_SIZE];
} Packet;

// Acknowledgment structure
typedef struct {
    int seq_num;
    int ack;
} Ack;

int main() {
    int client_fd;
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);
    
    // Create socket
    if ((client_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    // Set timeout for receive
    struct timeval tv;
    tv.tv_sec = TIMEOUT_SEC;
    tv.tv_usec = 0;
    if (setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        perror("Set timeout failed");
        exit(EXIT_FAILURE);
    }
    
    // Configure server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr) <= 0) {
        perror("Invalid address");
        exit(EXIT_FAILURE);
    }
    
    printf("Client started. Sending 'Hi' to server...\n");
    
    // Send "Hi" with retry mechanism
    Packet send_packet;
    send_packet.seq_num = 1;
    strcpy(send_packet.data, "Hi");
    
    int retries = 0;
    int ack_received = 0;
    
    while (retries < MAX_RETRIES && !ack_received) {
        sendto(client_fd, &send_packet, sizeof(Packet), 0,
              (struct sockaddr *)&server_addr, addr_len);
        printf("Sent: Hi (seq: %d, attempt: %d)\n", send_packet.seq_num, retries + 1);
        
        // Wait for acknowledgment
        Ack ack;
        int n = recvfrom(client_fd, &ack, sizeof(Ack), 0,
                        (struct sockaddr *)&server_addr, &addr_len);
        
        if (n > 0 && ack.seq_num == send_packet.seq_num && ack.ack == 1) {
            ack_received = 1;
            printf("Received acknowledgment for seq: %d\n", send_packet.seq_num);
        } else {
            retries++;
            if (retries < MAX_RETRIES) {
                printf("No acknowledgment, retrying...\n");
            }
        }
    }
    
    if (!ack_received) {
        printf("Failed to send message after %d retries\n", MAX_RETRIES);
        close(client_fd);
        return 1;
    }
    
    // Wait for server's response
    printf("Waiting for server response...\n");
    
    Packet recv_packet;
    retries = 0;
    int response_received = 0;
    
    while (retries < MAX_RETRIES && !response_received) {
        int n = recvfrom(client_fd, &recv_packet, sizeof(Packet), 0,
                        (struct sockaddr *)&server_addr, &addr_len);
        
        if (n > 0) {
            printf("Received response: %s from server (seq: %d)\n", 
                   recv_packet.data, recv_packet.seq_num);
            
            // Send acknowledgment for response
            Ack response_ack;
            response_ack.seq_num = recv_packet.seq_num;
            response_ack.ack = 1;
            
            sendto(client_fd, &response_ack, sizeof(Ack), 0,
                  (struct sockaddr *)&server_addr, addr_len);
            printf("Sent acknowledgment for response seq: %d\n", recv_packet.seq_num);
            
            response_received = 1;
        } else {
            retries++;
            if (retries < MAX_RETRIES) {
                printf("No response, waiting again...\n");
            }
        }
    }
    
    if (!response_received) {
        printf("Failed to receive response after %d retries\n", MAX_RETRIES);
    }
    
    close(client_fd);
    return 0;
}
