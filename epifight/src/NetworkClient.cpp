#include "../include/NetworkClient.hh"
#include <iostream>
#include <string>
#include <cstring>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
#else
#include <unistd.h>
#include <arpa/inet.h>
#endif

NetworkClient::NetworkClient(const std::string &ip, int port) {
#ifdef _WIN32
	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		std::cerr << "WSAStartup failed" << std::endl;
		exit(1);
	}
#endif
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd < 0) {
		perror("socket");
		exit(1);
	}

	sockaddr_in serv_addr{};
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(port);
	inet_pton(AF_INET, ip.c_str(), &serv_addr.sin_addr);

	if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
		perror("connect");
		exit(1);
	}
}

void NetworkClient::sendLogin(const std::string &login) {
	std::string msg = login + "\n";
	send(sockfd, msg.c_str(), msg.length(), 0);
	std::cout << "[Client] Login envoyé: " << login << std::endl;
}

void NetworkClient::sendAttack(int attackId) {
	std::string msg = std::to_string(attackId) + "\n";
	send(sockfd, msg.c_str(), msg.length(), 0);
	std::cout << "[Client] Attaque envoyée: " << msg;
}

int NetworkClient::receiveAttack() {
	char buffer[1024];
	memset(buffer, 0, sizeof(buffer));
	int bytes = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
	if (bytes <= 0) {
		std::cerr << "[Client] Erreur de réception." << std::endl;
		return -1;
	}
	int received = std::stoi(std::string(buffer));
	std::cout << "[Client] Attaque reçue: " << received << std::endl;
	return received;
}

NetworkClient::~NetworkClient() {
#ifdef _WIN32
	closesocket(sockfd);
	WSACleanup();
#else
	close(sockfd);
#endif
}