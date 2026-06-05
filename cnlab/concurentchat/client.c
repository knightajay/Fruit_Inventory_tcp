#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8888
#define BUFFER_SIZE 2048

// Thread function to continuously receive messages from the server
void *receive_handler(void *arg) {
    int sockfd = *(int*)arg;
    char buffer[BUFFER_SIZE];
    int read_size;

    while ((read_size = recv(sockfd, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[read_size] = '\0';
        // Print received message. Carriage return ensures it doesn't mess up the typing line
        printf("\r%s", buffer); 
        printf("You: ");
        fflush(stdout);
    }

    printf("\nDisconnected from server.\n");
    exit(0);
}

int main() {
    int sockfd;
    struct sockaddr_in server;
    char message[1024];
    pthread_t recv_thread;

    // Create socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("Could not create socket");
        return 1;
    }

    server.sin_addr.s_addr = inet_addr("127.0.0.1");
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    // Connect to server
    if (connect(sockfd, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Connect failed. Error");
        return 1;
    }

    printf("Connected to the Chat Server.\n");

    // Create a thread to receive messages in the background
    if (pthread_create(&recv_thread, NULL, receive_handler, (void*)&sockfd) < 0) {
        perror("Could not create receive thread");
        return 1;
    }

    // Main loop: Send messages
    while (1) {
        printf("You: ");
        fgets(message, sizeof(message), stdin);
        
        if (send(sockfd, message, strlen(message), 0) < 0) {
            perror("Send failed");
            return 1;
        }
    }

    close(sockfd);
    return 0;
}
