#ifndef SERVER_H
#define SERVER_H

#include <string>
#include <thread>
#include <vector>
#include "Database.h"
#include <mutex>

class Server {
public:
    Server(int port, Database* database);
    ~Server();

    void start();
    void stop();

private:
    int port;
    int serverSocket;
    bool running;
    Database* db;
    std::vector<std::thread> clientThreads;

    void acceptConnections();
    void handleClient(int clientSocket);
    std::string executeQueryAndGetResult(const std::string& query);
    std::mutex cout_redirect_mutex;
};

#endif
