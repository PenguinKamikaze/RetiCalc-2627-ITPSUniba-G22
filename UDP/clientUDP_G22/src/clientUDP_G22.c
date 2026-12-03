/*
 ============================================================================
 Name        : clientUDP_G22.c
 Author      : G22 - Paparusso Pietro, Monticelli Riccardo
 Description : Client UDP - Esonero Reti di Calcolatori 2026-27
 ============================================================================
 */

#if defined WIN32
#include <winsock.h>
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h> // per gethostbyname()
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h> // per isalnum()

#define BUFFERSIZE 512
#define MSG_INIZIALE "Ciao server, sono il client!" // primo messaggio al server

void ErrorHandler(char *errorMessage) {
	printf("%s", errorMessage);
}

void ClearWinSock() {
#if defined WIN32
	WSACleanup();
#endif
}

int main(void) {
	// senza questa riga la console di Eclipse mostra le printf in ritardo
	setvbuf(stdout, NULL, _IONBF, 0);

#if defined WIN32
	WSADATA wsaData;
	int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		printf("error at WSAStartup\n");
		return -1;
	}
#endif

	// LETTURA DA TASTIERA DEL NOME DELL'HOST E DELLA PORTA DEL SERVER
	char nomeHost[BUFFERSIZE];
	int port;
	printf("Inserisci il nome dell'host del server: ");
	scanf("%s", nomeHost);
	printf("Inserisci il numero di porta del server: ");
	scanf("%d", &port);
	int c;
	while ((c = getchar()) != '\n' && c != EOF) {
		// svuota il resto della riga: dopo si leggono righe intere con fgets
	}

	// RISOLUZIONE DEL NOME DELL'HOST (DNS)
	struct hostent *host = gethostbyname(nomeHost);
	if (host == NULL) {
		ErrorHandler("gethostbyname() failed.\n");
		ClearWinSock();
		return -1;
	}
	struct in_addr *ina = (struct in_addr*) host->h_addr_list[0];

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
	sad.sin_addr = *ina; // IP ottenuto da gethostbyname()

	struct sockaddr_in fromAddr; // indirizzo da cui arriva la risposta
	int fromSize;
	char buf[BUFFERSIZE];
	int respStringLen;

	// INVIO DEL MESSAGGIO INIZIALE AL SERVER
	char *iniziale = MSG_INIZIALE;
	if (sendto(sock, iniziale, strlen(iniziale), 0, (struct sockaddr*) &sad, sizeof(sad)) != (int) strlen(iniziale)) {
		ErrorHandler("sendto() sent different number of bytes than expected\n");
		closesocket(sock);
		ClearWinSock();
		return -1;
	}

	// RICEZIONE DELLA STRINGA "OK"
	fromSize = sizeof(fromAddr);
	respStringLen = recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr*) &fromAddr, &fromSize);
	if (respStringLen < 0) {
		ErrorHandler("recvfrom() failed.\n");
		closesocket(sock);
		ClearWinSock();
		return -1;
	}
	buf[respStringLen] = '\0';
	printf("%s\n", buf);

	char stringa[BUFFERSIZE];
	while (1) {
		// LETTURA DI UNA STRINGA ALFANUMERICA (riga vuota = fine)
		printf("Inserisci una stringa alfanumerica (Invio per terminare): ");
		if (fgets(stringa, BUFFERSIZE, stdin) == NULL) {
			break; // input terminato
		}
		int len = strlen(stringa);
		while (len > 0 && (stringa[len - 1] == '\n' || stringa[len - 1] == '\r')) {
			len--;
			stringa[len] = '\0'; // toglie l'invio finale
		}
		if (len == 0) {
			break; // stringa vuota: il client termina
		}

		// CONTROLLO: solo lettere e cifre
		int valida = 1;
		int i;
		for (i = 0; i < len; i++) {
			if (!isalnum((unsigned char) stringa[i])) {
				valida = 0;
			}
		}
		if (!valida) {
			printf("La stringa deve contenere solo lettere e numeri.\n");
			continue;
		}

		// INVIO DELLA STRINGA AL SERVER
		if (sendto(sock, stringa, len, 0, (struct sockaddr*) &sad, sizeof(sad)) != len) {
			ErrorHandler("sendto() sent different number of bytes than expected\n");
			break;
		}

		// RICEZIONE DELLA STRINGA CON LE VOCALI IN MAIUSCOLO
		fromSize = sizeof(fromAddr);
		respStringLen = recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr*) &fromAddr, &fromSize);
		if (respStringLen < 0) {
			ErrorHandler("recvfrom() failed.\n");
			break;
		}
		buf[respStringLen] = '\0';
		printf("Stringa ricevuta dal server: %s\n", buf);
	}

	// CHIUSURA DELLA SOCKET
	closesocket(sock);
	ClearWinSock();
	return 0;
}
