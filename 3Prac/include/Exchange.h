#ifndef EXCHANGE_H
#define EXCHANGE_H

#include <string>
#include <mutex>
#include "Vector.h"
#include "Map.h"
#include "HttpServer.h"


class DbClient {
public:
    DbClient(const std::string& host, int port);
    ~DbClient();
    
    std::string executeQuery(const std::string& query);
    bool connect();
    void disconnect();
    
private:
    std::string host;
    int port;
    int sock;
    bool connected;
};


struct ExchangeConfig {
    Vector<std::string> lots;
    std::string databaseIp;
    int databasePort;
    int httpPort;
};

class Exchange {
public:
    Exchange(const std::string& configPath);
    ~Exchange();
    
    void start();
    void stop();
    
    
    void handleCreateUser(const HttpRequest& req, HttpResponse& res);
    void handleCreateOrder(const HttpRequest& req, HttpResponse& res);
    void handleGetOrders(const HttpRequest& req, HttpResponse& res);
    void handleDeleteOrder(const HttpRequest& req, HttpResponse& res);
    void handleGetLots(const HttpRequest& req, HttpResponse& res);
    void handleGetPairs(const HttpRequest& req, HttpResponse& res);
    void handleGetBalance(const HttpRequest& req, HttpResponse& res);
    void handleUpdateBalance(const HttpRequest& req, HttpResponse& res);

private:
    ExchangeConfig config;
    HttpServer* httpServer;
    std::mutex dbMutex;
    
    void loadConfig(const std::string& configPath);
    void initializeDatabase();
    void initializeLots();
    void initializePairs();
    
    
    std::string generateKey();
    std::string dbQuery(const std::string& query);
    int getUserIdByKey(const std::string& key);
    double getUserLotBalance(int userId, int lotId);
    void updateUserLotBalance(int userId, int lotId, double quantity);
    void matchOrders(int pairId, const std::string& type, double price, int userId, int orderId);
    int getLotIdByName(const std::string& name);
    std::string getLotNameById(int lotId);
    int getPairIdByName(const std::string& name);
    
    Vector<Map> parseDbResult(const std::string& result);
};

#endif
