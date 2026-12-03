/*
 ============================================================================
 Name        : serverUDP_G22.c
 Author      : G22 - Paparusso Pietro, Monticelli Riccardo
 Description : Server UDP - Esonero Reti di Calcolatori 2026-27
 ============================================================================
 */

#if defined WIN32
#include <winsock.h>
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h> // per gethostbyaddr()
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h> // per toupper()

#define PORT 48000        // numero di porta di default
#define BUFFERSIZE 512
#define MSG_INIZIALE "Ciao server, sono il client!" // primo messaggio del client

void ErrorHandler(char *errorMessage) {
	printf("%s", errorMessage);
}

void ClearWinSock() {
#if defined WIN32
	WSACleanup();
#endif
}

int main(int argc, char *argv[]) {
	// senza questa riga la console di Eclipse mostra le printf in ritardo
	setvbuf(stdout, NULL, _IONBF, 0);

	int port;
	if (argc > 1) {
		port = atoi(argv[1]); // porta passata come argomento
	} else {
		port = PORT; // porta di default
	}
	if (port < 0) {
		printf("bad port number %s \n", argv[1]);
		return 0;
	}

#if defined WIN32 // inizializzazione di Winsock
	WSADATA wsaData;
	int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		ErrorHandler("Error at WSAStartup()\n");
		return 0;
	}
#endif

	// CREAZIONE DELLA SOCKET
	int sock;
	if ((sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
		ErrorHandler("socket() failed.\n");
		ClearWinSock();
		return -1;
	}

	// COSTRUZIONE DELL'INDIRIZZO DEL SERVER
	struct sockaddr_in sad;
	memset(&sad, 0, sizeof(sad));
	sad.sin_family = AF_INET;
	sad.sin_port = htons(port);
	// 0.0.0.0 = tutte le interfacce di rete: il server riceve pacchetti
	// sia dallo stesso PC sia dagli altri PC della rete
	sad.sin_addr.s_addr = inet_addr("0.0.0.0");

	// BIND DELLA SOCKET
	if (bind(sock, (struct sockaddr*) &sad, sizeof(sad)) < 0) {
		ErrorHandler("bind() failed.\n");
		closesocket(sock);
		ClearWinSock();
		return -1;
	}

	struct sockaddr_in cad; // indirizzo del client che ha inviato il pacchetto
	int cliAddrLen;
	char buf[BUFFERSIZE];
	int recvMsgSize;

	printf("Server UDP in attesa di pacchetti sulla porta %d...\n", port);

	while (1) { // il server rimane sempre in attesa di altri pacchetti
		// RICEZIONE DI UN PACCHETTO
		cliAddrLen = sizeof(cad);
		recvMsgSize = recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr*) &cad, &cliAddrLen);
		if (recvMsgSize < 0) {
			ErrorHandler("recvfrom() failed.\n");
			continue;
		}
		buf[recvMsgSize] = '\0'; // \0 per far capire a printf dove finisce la stringa

		if (strcmp(buf, MSG_INIZIALE) == 0) {
			// MESSAGGIO INIZIALE: si ricava il nome dell'host del client con il DNS
			struct hostent *host = gethostbyaddr((char*) &cad.sin_addr, 4, AF_INET);
			char *nomeHost;
			if (host != NULL) {
				nomeHost = host->h_name;
			} else {
				nomeHost = inet_ntoa(cad.sin_addr); // nome non trovato: si mostra l'IP
			}
			printf("%s ricevuto dal client con nomehost: %s\n", buf, nomeHost);

			// INVIO DELLA STRINGA "OK" AL CLIENT
			char *ok = "OK";
			if (sendto(sock, ok, strlen(ok), 0, (struct sockaddr*) &cad, sizeof(cad)) != (int) strlen(ok)) {
				ErrorHandler("sendto() sent different number of bytes than expected\n");
			}
		} else {
			// STRINGA DEL CLIENT: ogni vocale viene convertita in maiuscolo
			printf("Stringa ricevuta: %s\n", buf);
			int i;
			for (i = 0; i < recvMsgSize; i++) {
				char c = buf[i];
				if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') {
					buf[i] = toupper(c);
				}
			}
			printf("Stringa inviata:  %s\n", buf);

			// INVIO DELLA STRINGA MANIPOLATA ALLO STESSO CLIENT
			if (sendto(sock, buf, recvMsgSize, 0, (struct sockaddr*) &cad, sizeof(cad)) != recvMsgSize) {
				ErrorHandler("sendto() sent different number of bytes than expected\n");
			}
		}
	}

	// non si arriva mai qui: il server resta sempre in attesa
	closesocket(sock);
	ClearWinSock();
	return 0;
}
