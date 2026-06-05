#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/shm.h>
#include <sys/ipc.h>
#include <semaphore.h>
#include <signal.h>

#define MAX_TRADERS 5
#define MAX_ITEMS 5
#define MAX_ORDERS 100
#define MAX_TRADES 500
#define PORT 8080

// --- Common Network & Protocol Structures ---
typedef enum { BUY, SELL, VIEW_ORDER, VIEW_TRADE, ACK, ERROR } MsgType;

typedef struct {
    MsgType type;
    int trader_id;
    int item_code;
    int qty;
    int price;
    char payload[2048]; // Used to send view strings back to the client
} Packet;

// --- Server Side Shared Memory Structures ---
typedef struct {
    int trader_id;
    int qty;
    int price;
    int timestamp;
} Order;

typedef struct {
    int buyer_id;
    int seller_id;
    int item_code;
    int qty;
    int price;
} Trade;

typedef struct {
    Order buys[MAX_ORDERS];
    int buy_count;
    Order sells[MAX_ORDERS];
    int sell_count;
} ItemBook;

typedef struct {
    sem_t mutex;
    ItemBook book[MAX_ITEMS + 1]; // 1-indexed for items 1-5
    Trade trades[MAX_TRADES];
    int trade_count;
    int time_counter;
} SharedData;

// Global variables for cleanup
int shm_id;
SharedData *shm;
int server_fd;
pid_t parent_pid;

// Signal handler to gracefully clean up IPC resources
void handle_sigint(int sig) {
    if (getpid() == parent_pid) {
        printf("\nShutting down server. Cleaning up Shared Memory and Semaphores...\n");
        sem_destroy(&shm->mutex);
        shmdt(shm);
        shmctl(shm_id, IPC_RMID, NULL);
        close(server_fd);
    }
    exit(0);
}

// --- Matching Engine ---
void process_buy(Packet *pkt) {
    sem_wait(&shm->mutex);
    ItemBook *ib = &shm->book[pkt->item_code];
    int remaining_qty = pkt->qty;

    while (remaining_qty > 0) {
        int best_idx = -1;
        int best_price = 9999999;
        int oldest_time = 9999999;

        // Find the best sell order: Price <= Buy Price, minimum price, FCFS
        for (int i = 0; i < ib->sell_count; i++) {
            if (ib->sells[i].price <= pkt->price) {
                if (ib->sells[i].price < best_price || 
                   (ib->sells[i].price == best_price && ib->sells[i].timestamp < oldest_time)) {
                    best_price = ib->sells[i].price;
                    oldest_time = ib->sells[i].timestamp;
                    best_idx = i;
                }
            }
        }

        if (best_idx == -1) break; // No match

        int trade_qty = (remaining_qty < ib->sells[best_idx].qty) ? remaining_qty : ib->sells[best_idx].qty;
        
        // Record Trade
        shm->trades[shm->trade_count++] = (Trade){pkt->trader_id, ib->sells[best_idx].trader_id, pkt->item_code, trade_qty, best_price};
        
        remaining_qty -= trade_qty;
        ib->sells[best_idx].qty -= trade_qty;

        // Remove exhausted sell order
        if (ib->sells[best_idx].qty == 0) {
            for (int i = best_idx; i < ib->sell_count - 1; i++) ib->sells[i] = ib->sells[i + 1];
            ib->sell_count--;
        }
    }

    if (remaining_qty > 0) {
        ib->buys[ib->buy_count++] = (Order){pkt->trader_id, remaining_qty, pkt->price, shm->time_counter++};
    }
    sem_post(&shm->mutex);
}

void process_sell(Packet *pkt) {
    sem_wait(&shm->mutex);
    ItemBook *ib = &shm->book[pkt->item_code];
    int remaining_qty = pkt->qty;

    while (remaining_qty > 0) {
        int best_idx = -1;
        int best_price = -1;
        int oldest_time = 9999999;

        // Find best buy order: Price >= Sell Price, maximum price, FCFS
        for (int i = 0; i < ib->buy_count; i++) {
            if (ib->buys[i].price >= pkt->price) {
                if (ib->buys[i].price > best_price || 
                   (ib->buys[i].price == best_price && ib->buys[i].timestamp < oldest_time)) {
                    best_price = ib->buys[i].price;
                    oldest_time = ib->buys[i].timestamp;
                    best_idx = i;
                }
            }
        }

        if (best_idx == -1) break; // No match

        int trade_qty = (remaining_qty < ib->buys[best_idx].qty) ? remaining_qty : ib->buys[best_idx].qty;
        
        // Record Trade
        shm->trades[shm->trade_count++] = (Trade){ib->buys[best_idx].trader_id, pkt->trader_id, pkt->item_code, trade_qty, best_price};
        
        remaining_qty -= trade_qty;
        ib->buys[best_idx].qty -= trade_qty;

        // Remove exhausted buy order
        if (ib->buys[best_idx].qty == 0) {
            for (int i = best_idx; i < ib->buy_count - 1; i++) ib->buys[i] = ib->buys[i + 1];
            ib->buy_count--;
        }
    }

    if (remaining_qty > 0) {
        ib->sells[ib->sell_count++] = (Order){pkt->trader_id, remaining_qty, pkt->price, shm->time_counter++};
    }
    sem_post(&shm->mutex);
}

// --- Client Request Handlers ---
void handle_client(int client_sock) {
    Packet pkt, response;
    
    while (recv(client_sock, &pkt, sizeof(Packet), 0) > 0) {
        memset(&response, 0, sizeof(Packet));
        response.type = ACK;

        if (pkt.type == BUY) {
            process_buy(&pkt);
            strcpy(response.payload, "Buy order processed.");
        } 
        else if (pkt.type == SELL) {
            process_sell(&pkt);
            strcpy(response.payload, "Sell order processed.");
        } 
        else if (pkt.type == VIEW_ORDER) {
            sem_wait(&shm->mutex);
            char buffer[2048] = "Item | Best Buy (Qty@Price) | Best Sell (Qty@Price)\n-------------------------------------------------\n";
            for (int i = 1; i <= MAX_ITEMS; i++) {
                int max_buy = -1, max_buy_qty = 0;
                int min_sell = 999999, min_sell_qty = 0;
                
                for(int j=0; j<shm->book[i].buy_count; j++) {
                    if (shm->book[i].buys[j].price > max_buy) {
                        max_buy = shm->book[i].buys[j].price;
                        max_buy_qty = shm->book[i].buys[j].qty;
                    }
                }
                for(int j=0; j<shm->book[i].sell_count; j++) {
                    if (shm->book[i].sells[j].price < min_sell) {
                        min_sell = shm->book[i].sells[j].price;
                        min_sell_qty = shm->book[i].sells[j].qty;
                    }
                }
                
                char line[128];
                sprintf(line, " %d   | ", i);
                if (max_buy != -1) sprintf(line + strlen(line), "%4d @ $%d | ", max_buy_qty, max_buy);
                else strcat(line, "      None       | ");
                
                if (min_sell != 999999) sprintf(line + strlen(line), "%4d @ $%d\n", min_sell_qty, min_sell);
                else strcat(line, "      None\n");
                
                strcat(buffer, line);
            }
            sem_post(&shm->mutex);
            strcpy(response.payload, buffer);
        }
        else if (pkt.type == VIEW_TRADE) {
            sem_wait(&shm->mutex);
            char buffer[2048] = "Your Trades:\nRole   | Item | Qty | Price | Counterparty\n---------------------------------------------\n";
            int found = 0;
            for (int i = 0; i < shm->trade_count; i++) {
                Trade t = shm->trades[i];
                if (t.buyer_id == pkt.trader_id) {
                    sprintf(buffer + strlen(buffer), "BUYER  |  %d   | %3d | $%3d | Trader %d\n", t.item_code, t.qty, t.price, t.seller_id);
                    found = 1;
                } else if (t.seller_id == pkt.trader_id) {
                    sprintf(buffer + strlen(buffer), "SELLER |  %d   | %3d | $%3d | Trader %d\n", t.item_code, t.qty, t.price, t.buyer_id);
                    found = 1;
                }
            }
            if (!found) strcat(buffer, "No trades found.\n");
            sem_post(&shm->mutex);
            strcpy(response.payload, buffer);
        }
        
        send(client_sock, &response, sizeof(Packet), 0);
    }
    close(client_sock);
    exit(0);
}

int main() {
    parent_pid = getpid();
    signal(SIGINT, handle_sigint);

    // Initialize Shared Memory
    shm_id = shmget(IPC_PRIVATE, sizeof(SharedData), IPC_CREAT | 0666);
    if (shm_id < 0) { perror("shmget failed"); exit(1); }
    shm = (SharedData *)shmat(shm_id, NULL, 0);
    memset(shm, 0, sizeof(SharedData));
    
    // Initialize Semaphore in Shared Memory
    sem_init(&shm->mutex, 1, 1);

    // Setup Socket
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, MAX_TRADERS);

    printf("Server running on port %d. Press Ctrl+C to terminate.\n", PORT);

    while (1) {
        int client_sock = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (fork() == 0) {
            close(server_fd);
            handle_client(client_sock);
        }
        close(client_sock);
    }
    return 0;
}
