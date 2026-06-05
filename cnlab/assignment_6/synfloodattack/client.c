/*
 * victim_monitor.c
 * ================
 * Runs on h2 (10.0.0.2).  Opens a RAW socket in receive mode,
 * inspects every incoming TCP segment, counts pure SYN packets
 * (SYN=1, ACK=0), and prints a live rate table every 2 seconds.
 *
 * Compile:  gcc -O2 -o victim_monitor victim_monitor.c
 * Run:      sudo ./victim_monitor
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>

#include <sys/socket.h>
#include <sys/types.h>
#include <sys/time.h>

#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>

#include <arpa/inet.h>

/* ---------------------------------------------------------------
 * Globals
 * --------------------------------------------------------------- */
static volatile int running     = 1;
static long         total_syn   = 0;
static long         interval_syn= 0;

/* Unique source IPs seen (simple fixed-size table) */
#define MAX_UNIQUE_IPS 64
static uint32_t unique_ips[MAX_UNIQUE_IPS];
static int      unique_count = 0;

static void record_src_ip(uint32_t ip)
{
    int i;
    for (i = 0; i < unique_count; i++)
        if (unique_ips[i] == ip) return;
    if (unique_count < MAX_UNIQUE_IPS)
        unique_ips[unique_count++] = ip;
}

static void sigint_handler(int sig)
{
    (void)sig;
    running = 0;
}

/* ---------------------------------------------------------------
 * main
 * --------------------------------------------------------------- */
int main(void)
{
    int             raw_sock;
    char            buf[65535];
    struct iphdr   *iph;
    struct tcphdr  *tcph;
    int             ip_hdr_len;
    struct sockaddr saddr;
    socklen_t       saddr_len;
    struct timeval  tv_last, tv_now;
    double          elapsed;
    double          rate;
    int             i;

    signal(SIGINT, sigint_handler);

    /*
     * AF_INET + SOCK_RAW + IPPROTO_TCP:
     *   Receive ALL incoming TCP segments with their full IP header.
     *   No port binding needed — we inspect every TCP packet.
     */
    raw_sock = socket(AF_INET, SOCK_RAW, IPPROTO_TCP);
    if (raw_sock < 0) {
        perror("[!] socket() failed — need root");
        return EXIT_FAILURE;
    }

    /* 1-second receive timeout so the loop can check 'running' */
    struct timeval tv_timeout = { .tv_sec = 1, .tv_usec = 0 };
    setsockopt(raw_sock, SOL_SOCKET, SO_RCVTIMEO,
               &tv_timeout, sizeof(tv_timeout));

    printf("[*] Victim monitor active — listening for TCP SYN flood\n");
    printf("[*] Press Ctrl+C to stop.\n\n");
    printf("%-8s  %-12s  %-10s  %-14s\n",
           "Time(s)", "Total SYN", "SYN/s", "Unique src IPs");
    printf("--------  ------------  ----------  --------------\n");

    gettimeofday(&tv_last, NULL);

    while (running) {
        saddr_len = sizeof(saddr);
        int n = recvfrom(raw_sock, buf, sizeof(buf), 0, &saddr, &saddr_len);
        if (n < 0) {
            /* timeout — just fall through to check report interval */
            goto check_report;
        }
        if (n < (int)(sizeof(struct iphdr) + sizeof(struct tcphdr)))
            goto check_report;

        iph       = (struct iphdr *)buf;
        ip_hdr_len = iph->ihl * 4;

        if (iph->protocol != IPPROTO_TCP)
            goto check_report;
        if (n < ip_hdr_len + (int)sizeof(struct tcphdr))
            goto check_report;

        tcph = (struct tcphdr *)(buf + ip_hdr_len);

        /*
         * Pure SYN check: SYN=1, ACK=0
         * This is a connection-initiation request.
         * In a SYN flood the victim sees thousands of these
         * from (spoofed) sources that never complete the handshake.
         */
        if (tcph->syn == 1 && tcph->ack == 0) {
            total_syn++;
            interval_syn++;
            record_src_ip(iph->saddr);
        }

check_report:
        gettimeofday(&tv_now, NULL);
        elapsed = (tv_now.tv_sec  - tv_last.tv_sec) +
                  (tv_now.tv_usec - tv_last.tv_usec) / 1e6;

        if (elapsed >= 2.0) {
            /* Calculate wall-clock time since start for the Time column */
            static struct timeval tv_start = { 0, 0 };
            if (tv_start.tv_sec == 0) tv_start = tv_now;
            double total_elapsed = (tv_now.tv_sec  - tv_start.tv_sec) +
                                   (tv_now.tv_usec - tv_start.tv_usec) / 1e6;

            rate = (elapsed > 0) ? interval_syn / elapsed : 0;
            printf("%-8.1f  %-12ld  %-10.1f  %-14d\n",
                   total_elapsed, total_syn, rate, unique_count);

            /* Print spoofed source IPs seen so far */
            if (unique_count > 0) {
                printf("         Spoofed sources: ");
                for (i = 0; i < unique_count; i++) {
                    struct in_addr a = { .s_addr = unique_ips[i] };
                    printf("%s%s", inet_ntoa(a),
                           i < unique_count - 1 ? ", " : "\n");
                }
            }
            fflush(stdout);
            interval_syn = 0;
            tv_last = tv_now;
        }
    }

    printf("\n[*] Monitor stopped. Total SYN packets seen: %ld\n", total_syn);
    close(raw_sock);
    return EXIT_SUCCESS;
}
