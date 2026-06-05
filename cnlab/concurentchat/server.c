#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <time.h>

#define PORT 8888
#define MAX_CLIENTS 100
#define BUFFER_SIZE 1024

// Global variables for client management
int clients[MAX_CLIENTS];
int client_count = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// Function to log messages to the file
void log_message(const char *message) {
    pthread_mutex_lock(&mutex);
    FILE *fp = fopen("log.txt", "a");
    if (fp != NULL) {
        fprintf(fp, "%s", message);
        fclose(fp);
    }
    pthread_mutex_unlock(&mutex);
}

// Function to broadcast a message to all clients except the sender
void broadcast_message(const char *message, int sender_fd) {
    pthread_mutex_lock(&mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i] != sender_fd) {
            send(clients[i], message, strlen(message), 0);
        }
    }
    pthread_mutex_unlock(&mutex);
}

// Thread function to handle individual client communication
void *client_handler(void *arg) {
    int sockfd = *(int*)arg;
    char buffer[BUFFER_SIZE];
    char log_buffer[BUFFER_SIZE + 100];
    int read_size;
    time_t now;
    struct tm *t;

    // Read messages from the client continuously
    while ((read_size = recv(sockfd, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[read_size] = '\0';

        // Capture timestamp
        time(&now);
        t = localtime(&now);

        // Format message with timestamp and client FD (as a basic ID)
        snprintf(log_buffer, sizeof(log_buffer), "[%04d-%02d-%02d %02d:%02d:%02d] Client %d: %s",
                 t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, 
                 t->tm_hour, t->tm_min, t->tm_sec, sockfd, buffer);

        printf("%s", log_buffer); // Print to server console
        log_message(log_buffer);  // Save to log.txt
        broadcast_message(log_buffer, sockfd); // Send to other clients
    }

    if (read_size == 0) {
        printf("Client %d disconnected\n", sockfd);
    } else if (read_size == -1) {
        perror("recv failed");
    }

    // Remove client from the array upon disconnection
    pthread_mutex_lock(&mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i] == sockfd) {
            for (int j = i; j < client_count - 1; j++) {
                clients[j] = clients[j + 1];
            }
            client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&mutex);

    close(sockfd);
    free(arg); // Free the memory allocated for the file descriptor
    pthread_exit(NULL);
}

int main() {
    int server_fd, new_socket, *new_sock;
    struct sockaddr_in server, client;
    socklen_t c = sizeof(struct sockaddr_in);
    pthread_t thread_id;

    // Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("Could not create socket");
        return 1;
    }

    // Prepare the sockaddr_in structure
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    // Bind
    if (bind(server_fd, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Bind failed");
        return 1;
    }

    // Listen
    listen(server_fd, 5);
    printf("Server started. Waiting for incoming connections on port %d...\n", PORT);

    // Accept incoming connections
    while ((new_socket = accept(server_fd, (struct sockaddr *)&client, &c))) {
        printf("Accepted connection from %s:%d\n", inet_ntoa(client.sin_addr), ntohs(client.sin_port));

        pthread_mutex_lock(&mutex);
        if (client_count < MAX_CLIENTS) {
            clients[client_count++] = new_socket;
            
            // Allocate memory for the socket pointer to avoid race conditions between threads
            new_sock = malloc(sizeof(int));
            *new_sock = new_socket;

            if (pthread_create(&thread_id, NULL, client_handler, (void*)new_sock) < 0) {
                perror("Could not create thread");
                return 1;
            }
            // Detach the thread so its resources are freed automatically when it finishes
            pthread_detach(thread_id);
        } else {
            printf("Max clients reached. Connection rejected.\n");
            close(new_socket);
        }
        pthread_mutex_unlock(&mutex);
    }

    if (new_socket < 0) {
        perror("Accept failed");
        return 1;
    }

    return 0;
}
