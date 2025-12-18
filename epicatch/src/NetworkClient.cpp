#include "../include/NetworkClient.hh"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
#else
#include <arpa/inet.h>
#include <unistd.h>
#endif

namespace {
bool isVerbose() {
	const char* value = std::getenv("EPIC_VERBOSE");
	if (!value) return false;

	std::string s(value);
	std::transform(s.begin(), s.end(), s.begin(),
	               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s == "1" || s == "true" || s == "yes" || s == "on";
}
} // namespace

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
	const std::string msg = login + "\n";
	send(sockfd, msg.c_str(), msg.length(), 0);
	if (isVerbose()) {
		std::cout << "[NET] Login envoyé: " << login << std::endl;
	}
}

void NetworkClient::sendAttack(int attackId) {
	const std::string msg = std::to_string(attackId) + "\n";
	send(sockfd, msg.c_str(), msg.length(), 0);
	if (isVerbose()) {
		std::cout << "[NET] Attaque envoyée: " << msg;
	}
}

int NetworkClient::receiveAttack() {
	char buffer[1024];
	memset(buffer, 0, sizeof(buffer));
	const int bytes = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
	if (bytes <= 0) {
		std::cerr << "[NET] Erreur de réception." << std::endl;
		return -1;
	}
	const int received = std::stoi(std::string(buffer));
	if (isVerbose()) {
		std::cout << "[NET] Attaque reçue: " << received << std::endl;
	}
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
