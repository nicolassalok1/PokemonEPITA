#ifndef NETWORKCLIENT_HH
#define NETWORKCLIENT_HH

#include <string>

class NetworkClient {
public:
	NetworkClient(const std::string &ip, int port);
	void sendLogin(const std::string &login);
	void sendAttack(int attackId);
	int receiveAttack();
	~NetworkClient();

private:
	int sockfd;
};

#endif