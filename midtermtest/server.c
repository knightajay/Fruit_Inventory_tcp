#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <time.h>
#include <signal.h>

#define PORT 8080
#define MAX_CLIENTS 100

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    
    int client_sockets[MAX_CLIENTS];
    int num_clients = 0;
    int current_value = 0;
    int turn = 0;
    
    // Ignore SIGPIPE so the server doesn't crash if a client disconnects unexpectedly
    signal(SIGPIPE, SIG_IGN);

    for (int i = 0; i < MAX_CLIENTS; i++) {
        client_sockets[i] = 0;
    }

    // 1. Create listening socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    // 2. Bind socket to port 8080
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    // 3. Listen for connections
    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", PORT);

    fd_set readfds;
    struct timeval timeout;
    time_t last_send_time = time(NULL);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        int max_sd = server_fd;

        // Set timeout to 1 second for the round-robin interval
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        // select() waits for activity on the server_fd OR for 1 second to pass
        int activity = select(max_sd + 1, &readfds, NULL, NULL, &timeout);

        if (activity < 0) {
            perror("Select error");
        }

        // If there is an incoming connection
        if (activity > 0 && FD_ISSET(server_fd, &readfds)) {
            if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
                perror("Accept failed");
                exit(EXIT_FAILURE);
            }

            printf("New client connected.\n");

            // Increment value by 2
            current_value += 2;

            // Send to newly connected client immediately
            int net_val = htonl(current_value); // Convert to network byte order
            send(new_socket, &net_val, sizeof(net_val), 0);

            // Add new socket to array
            if (num_clients < MAX_CLIENTS) {
                client_sockets[num_clients++] = new_socket;
            } else {
                printf("Max clients reached. Connection rejected.\n");
                close(new_socket);
            }
        }

        // Handle Round Robin sending every 1 second
        time_t current_time = time(NULL);
        if (num_clients > 0 && difftime(current_time, last_send_time) >= 1.0) {
            
            // Ensure turn index is within bounds
            if (turn >= num_clients) {
                turn = 0;
            }

            int net_val = htonl(current_value);
            
            // Send to the client whose turn it is
            if (send(client_sockets[turn], &net_val, sizeof(net_val), 0) < 0) {
                // If send fails, client likely disconnected. Remove them.
                printf("Client disconnected.\n");
                close(client_sockets[turn]);
                
                // Shift remaining clients down
                for (int i = turn; i < num_clients - 1; i++) {
                    client_sockets[i] = client_sockets[i + 1];
                }
                num_clients--;
                // Do not increment turn, so we process the shifted client next
            } else {
                // Move to next client for the next second
                turn = (turn + 1) % num_clients;
            }
            
            // Reset the timer
            last_send_time = current_time;
        }
    }
    return 0;
}
