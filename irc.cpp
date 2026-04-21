#include "ft_irc.hpp"


void signalHandler(int sig)
{
    (void)sig;
    std::cout << "STOP SERVEUR" << std::endl;
    running = false;
}



int main(int argc, char **argv)
{
	if (argc != 3)
	{
		std::cout << "Format non valid : ./ircserv <port> <password>" << std::endl;
		return 0;
	}

	int port = atoi(argv[1]);
	std::string mdp = argv[2];

	signal(SIGINT, signalHandler);
	signal(SIGQUIT, signalHandler);
	Serveur serv(port, mdp);
}



void Serveur::init_serv(Serveur &serv)
{
	this->sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (this->sockfd < 0)
	{
		std::cout << "Error socket" << std::endl; // a remplacer ptet
		exit(1);
	}

	int opt = 1;
	if (setsockopt(this->sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
	{
		std::cout << "Error setsockopt" << std::endl; // a remplacer ptet
		exit(1);
	}

	sockaddr_in addr;
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = INADDR_ANY;
	addr.sin_port = htons(this->port);
	if (bind(this->sockfd, (sockaddr*)&addr, sizeof(addr)) < 0)
	{
		std::cout << "Error bind" << std::endl; // a remplacer ptet
		exit(1);
	}

	if (listen(this->sockfd, SOMAXCONN) < 0)
	{
	    std::cout << "Error listen" << std::endl; // a remplacer ptet
	    exit(1);
	}

	if (fcntl(this->sockfd, F_SETFL, O_NONBLOCK) < 0)
	{
	    std::cout << "Error fcntl" << std::endl; // a remplacer ptet
	    exit(1);
	}

	std::cout << "Server listening on port " << port << std::endl;
}



void Serveur::boucle_ecoute(Serveur &serv)
{

	pollfd serv_poll;
	serv_poll.fd = this->sockfd;
	serv_poll.events = POLLIN;
	this->list_fd.push_back(serv_poll);

	while (running)
	{
		int verif;
		verif = poll(this->list_fd.data(), this->list_fd.size(), -1);
		if (verif < 0)
		{
			std::cout << "Error poll" << std::endl;
			break;
		}

		for (size_t i = 0; i < this->list_fd.size(); i++)
		{
			if (this->list_fd[i].revents == 0)
				continue;
			
			if (this->list_fd[i].revents & POLLIN)
        	{
        	    if (this->list_fd[i].fd == sockfd) // un client rejoint
        	        newClient();
        	    else
        	        receiveClient(this->list_fd[i].fd); // un client envoie un message
        	}
			
			if (this->list_fd[i].revents && (POLLHUP | POLLERR))
				decoClient(this->list_fd[i].fd); // un client se deco ou a un erreur

			if (this->list_fd[i].fd && POLLOUT)
				sendClient(this->list_fd[i].fd);
		}
	}
	Clean();
}



void Serveur::newClient()
{
	int client_fd = accept(this->sockfd, NULL, NULL);

	if (client_fd < 0)
		return;

	if (fcntl(client_fd, F_SETFL, O_NONBLOCK) < 0)
	{
		std::cout << "Error fcntl" << std::endl; // a remplacer ptet
		return;
	}

	pollfd pfd;
    pfd.fd = client_fd;
    pfd.events = POLLIN;
	this->list_fd.push_back(pfd);
	this->list_clients[client_fd] = Client(client_fd);

	std::cout << "Client connecté: " << client_fd << std::endl;
}



void Serveur::receiveClient(int fd)
{
    char buffer[1024];

    int bytes = recv(fd, buffer, sizeof(buffer), 0);

    if (bytes == 0)
    {
        decoClient(fd);
        return;
    }
    if (bytes < 0)
        return;

    // stocker
    this->list_clients[fd].recvBuffer += std::string(buffer, bytes);

    // parser les lignes
    std::string &buf = this->list_clients[fd].recvBuffer;
    size_t pos;
    while ((pos = buf.find("\r\n")) != std::string::npos)
    {
        std::string line = buf.substr(0, pos);
        buf.erase(0, pos + 2);

        std::cout << "Reçu: " << line << std::endl;

        // parsing IRC
    }
}



void Serveur::decoClient(int fd)
{
    std::cout << "Client disconnected: " << fd << std::endl;

    close(fd);
    for (size_t i = 0; i < list_fd.size(); i++)
    {
        if (list_fd[i].fd == fd)
        {
            list_fd.erase(list_fd.begin() + i);
            break;
        }
    }
    list_clients.erase(fd);
}



void Serveur::sendClient(int fd)
{
    std::string &buffer = this->list_clients[fd].sendBuffer;

    if (buffer.empty())
        return;

    int bytes = send(fd, buffer.c_str(), buffer.size(), 0);
    if (bytes < 0)
        return;
    buffer.erase(0, bytes);

    // si plus rien à envoyer → désactiver POLLOUT
    if (buffer.empty())
    {
        for (size_t i = 0; i < list_fd.size(); i++)
        {
            if (list_fd[i].fd == fd)
            {
                list_fd[i].events &= ~POLLOUT;
                break;
            }
        }
    }
}



void Serveur::Clean()
{
	for (size_t i = 0; i < list_fd.size(); i++)
    {
        close(list_fd[i].fd);
    }
    list_fd.clear();
    list_clients.clear();
}