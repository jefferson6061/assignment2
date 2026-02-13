#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "lib/tdns/tdns-c.h"

/* A few macros that might be useful */
/* Feel free to add macros you want */
#define DNS_PORT 53
#define BUFFER_SIZE 2048



int main() {
    /* A few variable declarations that might be useful */
    /* You can add anything you want */
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];


    /* PART 1 TODO: Implement a DNS nameserver for the utexas.edu zone */

    /* 1. Create a UDP socket. */
	sockfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(sockfd < 0) {
		perror("socket");
		exit(1);
	}

    /* 2. Initialize the server address (INADDR_ANY, DNS_PORT) */
    /*    and bind the socket to this address. */
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	server_addr.sin_port = htons(DNS_PORT);
	
	if(bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
		perror("bind");
		close(sockfd);
		exit(1);
	}
    /* 3. Initialize a TDNS server context using TDNSInit(). */
    /*    This context will be used for all subsequent TDNS library calls. */
	struct TDNSServerContext *ctx = TDNSInit();
	

    /* 4. Create the utexas.edu zone with TDNSCreateZone(). */
    /*    - Add an A record for www.utexas.edu using TDNSAddRecord(). */
    /*    - Add an NS record for the UTCS nameserver ns.cs.utexas.edu. */
    /*    - Add an A record for ns.cs.utexas.edu. */

	TDNSCreateZone(ctx, "utexas.edu");

	// www.utexas.edu -> 40.0.0.1
	TDNSAddRecord(ctx, "utexas.edu", "www", "40.0.0.1", NULL);

	//NS delegation: cs.utexas.edu -> ns.cs.utexas.edu
	TDNSAddRecord(ctx, "utexas.edu", "cs", NULL, "ns.cs.utexas.edu");

	// A record for the delegated nameserver
	TDNSAddRecord(ctx, "cs.utexas.edu", "ns", "50.0.0.30", NULL);
    /* 5. Enter a loop to receive incoming DNS messages */
    /*    and parse each message using TDNSParseMsg(). */
	while(1) {
		ssize_t n = recvfrom(sockfd, buffer, BUFFER_SIZE, 0, (struct sockaddr *)&client_addr, &client_len);
	if (n < 0) {
		perror("recvfrom");
		continue;
	}
	struct TDNSParseResult parsed;
	memset(&parsed, 0, sizeof(parsed));
	uint8_t msg_type = TDNSParseMsg(buffer, (uint64_t)n, &parsed);

    /* 6. If the message is a query for A, AAAA, or NS records: */
    /*      - Look up the record with TDNSFind() and send a response. */
    /*    Otherwise, ignore the message. */
	if(msg_type == TDNS_QUERY) {
		if (parsed.qtype == A || parsed.qtype == AAAA || parsed.qtype == NS) {
			struct TDNSFindResult result;
			memset(&result, 0, sizeof(result));
			(void)TDNSFind(ctx, &parsed, &result);

			if(result.len > 0) {
				sendto(sockfd, result.serialized, result.len, 0, (struct sockaddr *)&client_addr, client_len);
			}
		}
	}
	}
	close(sockfd);
   	return 0;
}
