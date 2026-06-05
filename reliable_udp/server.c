#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <errno.h>

#define PORT 8888
#define BUFFER_SIZE 1024
#define TIMEOUT_SEC 2
#define MAX_RETRIES 3


// packet structre 
typedef struct {
	int seq_num;
	char data[BUFFER_SIZE];
}Packet ;

//ACK 
typedef struct {
	int seq_num ;
	int ack ;
}Ack ;

int main(){
	int server_fd ;
	struct sockaddr_in server_addr ,client_addr;
	socklen_t addr_len =sizeof(client_addr);


	if( (server_fd=socket(AF_INET ,SOCK_DGRAM ,0))<0){
		perror("socket creation failed");
		exit(-1);

	}


	// set timout for recieve

	struct timeval tv ;
	tv.tv_sec=TIMEOUT_SEC;
	tv.tv_usec =0;
	if(setsockopt(server_fd ,SOL_SOCKET ,SO_RCVTIMEO ,&tv ,sizeof(tv) )<0){


		perror("set timeout failed:");
		exit(-1);

	}

	//configuration
	memset(&server_addr ,0 ,sizeof(server_addr));
	server_addr.sin_family =AF_INET ;
	server_addr.sin_addr.s_addr =INADDR_ANY ;
	server_addr.sin_port =htons(PORT) ;
	//bind socket 

	if(bind(server_fd ,(struct sockaddr*)&server_addr ,sizeof(server_addr))<0)
	{
		perror("bind failed");
		exit(EXIT_FAILURE);
	}

	printf("server listen on port %d \n ",PORT);



	while(1){
		Packet recv_packet;
		int n = recvfrom(server_fd , &recv_packet , sizeof(Packet) , 0 ,(struct sockaddr*)&client_addr , &addr_len);


		if(n>0){
			printf("recieved %s from client (seq :%d )\n " ,recv_packet.data ,recv_packet.seq_num);


			// now after recieve send ack 
			Ack ack ;
			ack.seq_num=recv_packet.seq_num;
			ack.ack=1;
			sendto(server_fd , &ack ,sizeof(Ack) ,0 ,(struct sockaddr*)&client_addr ,addr_len);

			// if client say hi then only response hello  
			if(strcmp(recv_packet.data ,"Hi")==0){
				Packet response;
				response.seq_num=recv_packet.seq_num+1;
				strcpy(response.data , "Hello");
				// send response with retry mechanism 
				int retries =0;
				int ack_recieved=0;
				while(retries <MAX_RETRIES && !ack_recieved){
					sendto(server_fd ,&response ,sizeof(Packet),0,(struct sockaddr*)&client_addr ,addr_len);
					printf("send responose :HELLO (seq %d , attemot %d )\n ",response.seq_num ,retries+1 );
					//wait for ack
					Ack response_ack;
					n=recvfrom(server_fd ,&response_ack ,sizeof(Ack) ,0,(struct sockaddr*)&client_addr ,&addr_len);
					if(n>0 && response_ack.seq_num==response.seq_num && response_ack.ack==1){
						ack_recieved=1;
						printf("received acknowledgment for response seq %d\n",response.seq_num);
					}
					else{
						retries++;
						if(retries <MAX_RETRIES){
							printf("no acknowledgment . retriying \n");
						}
					}
				}
				if(!ack_recieved){
					printf("failed to deliver response after %d retries \n", MAX_RETRIES);
				}
			}// strcmp wala if  band hua hai
		}// recieved from client are closed here
	}// here while condition are closed
	close(server_fd);
	return 0;
}

