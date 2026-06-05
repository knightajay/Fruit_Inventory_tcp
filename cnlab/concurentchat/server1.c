#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <math.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    char buffer[BUFFER_SIZE];
    socklen_t addr_len = sizeof(client_addr);

    // Create UDP socket
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    memset(&client_addr, 0, sizeof(client_addr));

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    // Bind socket to port
    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    printf("Scientific UDP Server is running on port %d...\n", PORT);

    while (1) {
        int n = recvfrom(sockfd, (char *)buffer, BUFFER_SIZE, MSG_WAITALL, 
                        (struct sockaddr *) &client_addr, &addr_len);
        buffer[n] = '\0';

        int seq_num;
        char op[10];
        double num1 = 0.0, num2 = 0.0, result = 0.0;
        int valid_op = 1;

        // Parse the incoming string: "Seq Op Num1 Num2"
        sscanf(buffer, "%d %s %lf %lf", &seq_num, op, &num1, &num2);
        printf("Received request Seq: %d | Op: %s | N1: %.2lf | N2: %.2lf\n", seq_num, op, num1, num2);

        // Compute using math.h
        if (strcmp(op, "+") == 0) result = num1 + num2;
        else if (strcmp(op, "-") == 0) result = num1 - num2;
        else if (strcmp(op, "*") == 0) result = num1 * num2;
        else if (strcmp(op, "/") == 0) result = (num2 != 0) ? (num1 / num2) : NAN; // Handle div by 0
        else if (strcmp(op, "sin") == 0) result = sin(num1);
        else if (strcmp(op, "cos") == 0) result = cos(num1);
        else if (strcmp(op, "inv") == 0) result = (num1 != 0) ? (1.0 / num1) : NAN;
        else valid_op = 0;

        // Format the response
        char response[BUFFER_SIZE];
        if (valid_op) {
            snprintf(response, sizeof(response), "%d SUCCESS %lf", seq_num, result);
        } else {
            snprintf(response, sizeof(response), "%d ERROR Invalid_Operation", seq_num);
        }

        // Send response back to client
        sendto(sockfd, (const char *)response, strlen(response), MSG_CONFIRM, 
              (const struct sockaddr *) &client_addr, addr_len);
    }
    
    close(sockfd);
    return 0;
}
