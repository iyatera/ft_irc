#include <string>
#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <sstream>
#include <sys/types.h>
#include <sys/socket.h>   // socket, bind, listen, accept
#include <netinet/in.h>   // sockaddr_in
#include <arpa/inet.h>    // htons, inet_addr
#include <unistd.h>       // close
#include <fcntl.h>        // fcntl
#include <poll.h>         // poll
#include <cstring>        // memset
#include <signal.h>

#ifndef FT_IRC_HPP
#define  FT_IRC_HPP

bool running = true;

class Client
{

public:

    int fd;
    std::string recvBuffer;
    std::string sendBuffer;
    bool authenticated;

    Client()
	{}

    Client(int fd) : fd(fd), authenticated(false)
	{}

};

class Serveur
{

private:

	int port;
	std::string mdp;
	int sockfd;
	std::vector<pollfd> list_fd;
	std::map<int, Client> list_clients;

public:

	Serveur(int port, std::string mdp);
	~Serveur();

	void init_serv(Serveur &serv);
	void boucle_ecoute(Serveur &serv);
	void newClient();
	void receiveClient(int fd);
	void decoClient(int fd);
	void sendClient(int fd);
	void Clean();

};


#endif