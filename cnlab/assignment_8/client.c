#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8080

// --- Common Network Protocol Structure ---
typedef enum { BUY, SELL, VIEW_ORDER, VIEW_TRADE, ACK, ERROR } MsgType;

typedef struct {
    MsgType type;
    int trader_id;
    int item_code; // 1 to 5
    int qty;
    int price;
    char payload[2048];
} Packet;

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation error");
        return -1;
    }

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    // Assuming server is on the same machine
    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        printf("\nInvalid address/ Address not supported \n");
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("\nConnection Failed");
        return -1;
    }

    int trader_id;
    printf("=== Trading System Client ===\n");
    printf("Enter Trader ID (1-5): ");
    scanf("%d", &trader_id);

    while (1) {
        printf("\n----------------------------------\n");
        printf("1. Send Buy Request\n");
        printf("2. Send Sell Request\n");
        printf("3. View Order Status (Market Book)\n");
        printf("4. View Trade Status (Your Trades)\n");
        printf("5. Exit\n");
        printf("Choice: ");
        
        int choice;
        if (scanf("%d", &choice) != 1) break;

        Packet pkt;
        memset(&pkt, 0, sizeof(Packet));
        pkt.trader_id = trader_id;

        if (choice == 1 || choice == 2) {
            pkt.type = (choice == 1) ? BUY : SELL;
            printf("Enter Item Code (1-5): ");
            scanf("%d", &pkt.item_code);
            if(pkt.item_code < 1 || pkt.item_code > 5) {
                printf("Error: Item code must be between 1 and 5.\n");
                continue;
            }
            printf("Enter Quantity: ");
            scanf("%d", &pkt.qty);
            printf("Enter Unit Price: ");
            scanf("%d", &pkt.price);

            send(sock, &pkt, sizeof(Packet), 0);
            recv(sock, &pkt, sizeof(Packet), 0); // Wait for ACK
            printf("\nServer Response: %s\n", pkt.payload);
        }
        else if (choice == 3) {
            pkt.type = VIEW_ORDER;
            send(sock, &pkt, sizeof(Packet), 0);
            recv(sock, &pkt, sizeof(Packet), 0);
            printf("\n%s\n", pkt.payload);
        }
        else if (choice == 4) {
            pkt.type = VIEW_TRADE;
            send(sock, &pkt, sizeof(Packet), 0);
            recv(sock, &pkt, sizeof(Packet), 0);
            printf("\n%s\n", pkt.payload);
        }
        else if (choice == 5) {
            printf("Logging out...\n");
            break;
        }
        else {
            printf("Invalid choice. Try again.\n");
        }
    }

    close(sock);
    return 0;
}
