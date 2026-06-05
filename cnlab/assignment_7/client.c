#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 16001
#define SERVER_IP "127.0.0.1" // Change to server IP if on another machine
#define BUFFER_SIZE 256

int main() {
    int sock;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    char request[BUFFER_SIZE];

    // 1. Create Socket
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        exit(1);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    // 2. Connect to Server
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection to the server failed");
        exit(1);
    }
    printf("Connected to server.\n");

    // 3. Client Loop
    while (1) {
        int item_code, qty = 0;
        
        printf("\nEnter Item Code (-1 to close session): ");
        if (scanf("%d", &item_code) != 1) {
            while(getchar() != '\n'); // clear invalid input
            continue;
        }

        // Construct the request string based on user input
        if (item_code == -1) {
            sprintf(request, "1 000 0");
        } else {
            printf("Enter Quantity: ");
            scanf("%d", &qty);
            sprintf(request, "0 %d %d", item_code, qty);
        }

        // Send request
        send(sock, request, strlen(request) + 1, 0);

        // Receive response
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(sock, buffer, BUFFER_SIZE - 1, 0);
        if (bytes_received <= 0) {
            printf("Server disconnected.\n");
            break;
        }

        // Parse Response String
        int resp_type;
        sscanf(buffer, "%d", &resp_type);

        if (resp_type == 0) {
            // OK Response
            if (item_code == -1) {
                double total_amount;
                sscanf(buffer, "%*d %lf", &total_amount);
                printf(">> Session Closed. Total Cost of all purchases: %.2f\n", total_amount);
                break; // Exit the loop
            } else {
                double price;
                char name[50];
                sscanf(buffer, "%*d %lf %s", &price, name);
                printf(">> Added: %s | Cost for %d items: %.2f\n", name, qty, price);
            }
        } else {
            // Error Response (Prints everything after the "1 ")
            printf(">> ERROR: %s\n", buffer + 2); 
        }
    }

    // 4. Close connection
    close(sock);
    return 0;
}
