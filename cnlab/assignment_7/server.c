#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>

#define PORT 16001
#define BUFFER_SIZE 256

// Database Structure
struct Product {
    int code;
    char name[26];
    double price;
};

// Hardcoded Database
struct Product db[] = {
    {101, "USB8GB", 501.50},
    {102, "JKA4paper", 225.75},
    {103, "CDRW", 120.00},
    {104, "DVD", 250.00},
    {105, "IBMThinkpad600E", 40700.00},
    {106, "HPLaserJet1500", 15800.00}
};
int db_size = sizeof(db) / sizeof(db[0]);

// Signal handler to clean up zombie (defunct) child processes
void sigchld_handler(int s) {
    while(waitpid(-1, NULL, WNOHANG) > 0);
}

// Function to handle communication with a single client
void handle_client(int client_sock) {
    char buffer[BUFFER_SIZE];
    char response[BUFFER_SIZE];
    double total_cost = 0.0;

    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        
        // Wait to receive a request string from the client
        int bytes_received = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);
        if (bytes_received <= 0) {
            printf("Client disconnected unexpectedly.\n");
            break;
        }

        int req_type, item_code, qty;
        
        // Parse the request: "Request_Type Item_Code Qty"
        if (sscanf(buffer, "%d %d %d", &req_type, &item_code, &qty) != 3) {
            sprintf(response, "1 Protocol Error");
            send(client_sock, response, strlen(response) + 1, 0);
            continue;
        }

        if (req_type == 1) { 
            // Close Session Request
            sprintf(response, "0 %.2f", total_cost);
            send(client_sock, response, strlen(response) + 1, 0);
            break; 
            
        } else if (req_type == 0) { 
            // Item Lookup Request
            int found = 0;
            for (int i = 0; i < db_size; i++) {
                if (db[i].code == item_code) {
                    double item_total = db[i].price * qty;
                    total_cost += item_total;
                    
                    // Format OK response: 0 <price> <name>
                    sprintf(response, "0 %.2f %s", item_total, db[i].name);
                    found = 1;
                    break;
                }
            }
            if (!found) {
                sprintf(response, "1 Item is not found in database");
            }
            send(client_sock, response, strlen(response) + 1, 0);
            
        } else {
            // Invalid Request Type
            sprintf(response, "1 Protocol Error");
            send(client_sock, response, strlen(response) + 1, 0);
        }
    }
    
    close(client_sock);
    exit(0); // Exit child process
}

int main() {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size;
    struct sigaction sa;

    // 1. Create Socket
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("Socket creation failed");
        exit(1);
    }

    // Allow port reuse
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // 2. Bind Socket
    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(1);
    }

    // 3. Listen for connections
    if (listen(server_sock, 5) == 0) {
        printf("Server listening on port %d...\n", PORT);
    } else {
        perror("Listen failed");
        exit(1);
    }

    // Reap zombie processes setup
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("sigaction failed");
        exit(1);
    }

    // 4. Accept loop for concurrent clients
    while (1) {
        addr_size = sizeof(client_addr);
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &addr_size);
        if (client_sock < 0) {
            perror("Accept failed");
            continue;
        }

        printf("Connection accepted from %s:%d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        // Fork child to handle concurrent client
        pid_t pid = fork();
        if (pid == 0) {
            // Child process
            close(server_sock); // Child doesn't need the listening socket
            handle_client(client_sock);
        } else if (pid > 0) {
            // Parent process
            close(client_sock); // Parent doesn't need the connected socket
        } else {
            perror("Fork failed");
        }
    }

    close(server_sock);
    return 0;
}
