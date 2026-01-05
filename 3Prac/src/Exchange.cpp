#include "Exchange.h"
#include "SafeQuery.h"
#include "json.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <algorithm>

using namespace std;
using json = nlohmann::json;

DbClient::DbClient(const string& host, int port) 
    : host(host), port(port), sock(-1), connected(false) {
}

DbClient::~DbClient() {
    disconnect();
}

bool DbClient::connect() {
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        cerr << "Could not create socket for DB connection" << endl;
        return false;
    }

    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    if (inet_pton(AF_INET, host.c_str(), &serverAddr.sin_addr) <= 0) {
        cerr << "Invalid DB address" << endl;
        return false;
    }

    if (::connect(sock, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        cerr << "DB connection failed to " << host << ":" << port << endl;
        return false;
    }

    connected = true;
    return true;
}

void DbClient::disconnect() {
    if (sock != -1) {
        close(sock);
        sock = -1;
    }
    connected = false;
}

string DbClient::executeQuery(const string& query) {
    if (!connected && !connect()) {
        return "Error: Cannot connect to database";
    }

    if (send(sock, query.c_str(), query.length(), 0) < 0) {
        disconnect();
        return "Error: Send failed";
    }

    char buffer[8192];
    memset(buffer, 0, sizeof(buffer));
    int bytesReceived = recv(sock, buffer, sizeof(buffer) - 1, 0);

    if (bytesReceived <= 0) {
        disconnect();
        return "Error: Receive failed";
    }

    return string(buffer, bytesReceived);
}

Exchange::Exchange(const string& configPath) : httpServer(nullptr) {
    srand(time(nullptr));
    loadConfig(configPath);
    httpServer = new HttpServer(config.httpPort);
    
    
    httpServer->addRoute("POST", "/user", [this](const HttpRequest& req, HttpResponse& res) {
        handleCreateUser(req, res);
    });
    httpServer->addRoute("POST", "/order", [this](const HttpRequest& req, HttpResponse& res) {
        handleCreateOrder(req, res);
    });
    httpServer->addRoute("GET", "/order", [this](const HttpRequest& req, HttpResponse& res) {
        handleGetOrders(req, res);
    });
    httpServer->addRoute("DELETE", "/order", [this](const HttpRequest& req, HttpResponse& res) {
        handleDeleteOrder(req, res);
    });
    httpServer->addRoute("GET", "/lot", [this](const HttpRequest& req, HttpResponse& res) {
        handleGetLots(req, res);
    });
    httpServer->addRoute("GET", "/pair", [this](const HttpRequest& req, HttpResponse& res) {
        handleGetPairs(req, res);
    });
    httpServer->addRoute("GET", "/balance", [this](const HttpRequest& req, HttpResponse& res) {
        handleGetBalance(req, res);
    });
}

Exchange::~Exchange() {
    stop();
    if (httpServer) {
        delete httpServer;
    }
}

void Exchange::loadConfig(const string& configPath) {
    ifstream file(configPath);
    if (!file.is_open()) {
        throw runtime_error("Cannot open config file: " + configPath);
    }

    json j;
    try {
        file >> j;
    } catch (json::exception& e) {
        throw runtime_error("Invalid JSON in config file: " + string(e.what()));
    }
    file.close();

    if (j.contains("lots") && j["lots"].is_array()) {
        for (const auto& lot : j["lots"]) {
            if (lot.is_string()) {
                config.lots.push_back(lot.get<string>());
            }
        }
    }

    config.databaseIp = j.value("database_ip", "127.0.0.1");
    if (config.databaseIp == "localhost") config.databaseIp = "127.0.0.1";
    
    config.databasePort = j.value("database_port", 7432);
    config.httpPort = j.value("http_port", 8081);

    cout << "Config loaded:" << endl;
    cout << "  Database: " << config.databaseIp << ":" << config.databasePort << endl;
    cout << "  HTTP Port: " << config.httpPort << endl;
    cout << "  Lots: ";
    for (size_t i = 0; i < config.lots.size(); i++) {
        cout << config.lots[i];
        if (i < config.lots.size() - 1) cout << ", ";
    }
    cout << endl;
}

void Exchange::start() {
    cout << "Initializing database..." << endl;
    initializeDatabase();
    cout << "Starting HTTP server..." << endl;
    httpServer->start();
}

void Exchange::stop() {
    if (httpServer) {
        httpServer->stop();
    }
}

void Exchange::initializeDatabase() {
    initializeLots();
    initializePairs();
}

void Exchange::initializeLots() {
    string result = dbQuery(SafeQuery::selectAllLots());
    Vector<Map> existing = parseDbResult(result);
    cout << "Checking lots, found: " << existing.size() << " existing lots" << endl;
    if (!existing.empty()) {
        cout << "Lots already initialized" << endl;
        return;
    }

    for (size_t i = 0; i < config.lots.size(); i++) {
        string query = SafeQuery::insertLot(i + 1, config.lots[i]);
        string res = dbQuery(query);
        cout << "Insert lot " << config.lots[i] << ": " << res << endl;
    }
    cout << "Lots initialized: " << config.lots.size() << " lots" << endl;
}

void Exchange::initializePairs() {
    string result = dbQuery(SafeQuery::selectAllPairs());
    Vector<Map> existing = parseDbResult(result);
    cout << "Checking pairs, found: " << existing.size() << " existing pairs" << endl;
    if (!existing.empty()) {
        cout << "Pairs already initialized" << endl;
        return;
    }

    int pairCount = 0;
    for (size_t i = 0; i < config.lots.size(); i++) {
        for (size_t j = i + 1; j < config.lots.size(); j++) {
            string query = SafeQuery::insertPair(pairCount + 1, i + 1, j + 1);
            string res = dbQuery(query);
            cout << "Insert pair " << config.lots[i] << "/" << config.lots[j] << ": " << res << endl;
            pairCount++;
        }
    }
    cout << "Pairs initialized: " << pairCount << " pairs" << endl;
}

string Exchange::generateKey() {
    const char* hex = "0123456789abcdef";
    string key;
    for (int i = 0; i < 32; i++) {
        key += hex[rand() % 16];
    }
    return key;
}

string Exchange::dbQuery(const string& query) {
    lock_guard<mutex> lock(dbMutex);
    DbClient client(config.databaseIp, config.databasePort);
    string result = client.executeQuery(query);
    client.disconnect();
    return result;
}

int Exchange::getUserIdByKey(const string& key) {
    string result = dbQuery(SafeQuery::selectUserByKey(key));
    cout << "[DEBUG] getUserIdByKey query result: " << result << endl;
    Vector<Map> rows = parseDbResult(result);
    cout << "[DEBUG] Parsed rows count: " << rows.size() << endl;
    if (!rows.empty()) {
        cout << "[DEBUG] First row user_id value: '" << rows[0].get("user_id") << "'" << endl;
    }
    if (rows.empty()) return -1;
    
    string idStr = rows[0].get("user_id");
    if (idStr.empty()) return -1;
    
    try {
        return stoi(idStr);
    } catch (...) {
        return -1;
    }
}

double Exchange::getUserLotBalance(int userId, int lotId) {
    string result = dbQuery(SafeQuery::selectUserLot(userId, lotId));
    
    Vector<Map> rows = parseDbResult(result);
    if (rows.empty()) return 0.0;
    
    string quantityStr = rows[0].get("quantity");
    if (quantityStr.empty()) return 0.0;
    
    try {
        return stod(quantityStr);
    } catch (...) {
        return 0.0;
    }
}

void Exchange::updateUserLotBalance(int userId, int lotId, double quantity) {
    dbQuery(SafeQuery::deleteUserLot(userId, lotId));
    dbQuery(SafeQuery::insertUserLot(userId, lotId, quantity));
}

void Exchange::matchOrders(int pairId, const string& type, double price, int newOrderUserId, int newOrderId) {
    string pairResult = dbQuery(SafeQuery::selectPairById(pairId));
    Vector<Map> pairs = parseDbResult(pairResult);
    if (pairs.empty()) return;
    
    int firstLotId = stoi(pairs[0].get("first_lot_id"));
    int secondLotId = stoi(pairs[0].get("second_lot_id"));
    
    string oppositeType = (type == "buy") ? "sell" : "buy";
    
    string ordersResult = dbQuery(SafeQuery::selectOpenOrdersByPairAndType(pairId, oppositeType));
    Vector<Map> oppositeOrders = parseDbResult(ordersResult);
    
    for (size_t i = 0; i < oppositeOrders.size(); i++) {
        Map& existingOrder = oppositeOrders[i];
        int existingOrderId = stoi(existingOrder.get("order_id"));
        int existingUserId = stoi(existingOrder.get("user_id"));
        double existingQuantity = stod(existingOrder.get("quantity"));
        double existingPrice = stod(existingOrder.get("price"));
        
        bool priceMatch = false;
        if (type == "buy" && existingPrice <= price) {
            priceMatch = true;
        } else if (type == "sell" && existingPrice >= price) {
            priceMatch = true;
        }
        if (!priceMatch) continue;
        
        string currentOrderResult = dbQuery(SafeQuery::selectOrderById(newOrderId));
        Vector<Map> currentOrders = parseDbResult(currentOrderResult);
        if (currentOrders.empty() || !currentOrders[0].get("closed").empty()) break;
        
        double currentQuantity = stod(currentOrders[0].get("quantity"));
        
        double matchQuantity = min(existingQuantity, currentQuantity);
        double matchPrice = existingPrice; 
        
        time_t now = time(nullptr);
        string closedTime = to_string(now);
        
        if (type == "buy") {
            double buyerFirstBalance = getUserLotBalance(newOrderUserId, firstLotId);
            double sellerSecondBalance = getUserLotBalance(existingUserId, secondLotId);
            
            updateUserLotBalance(newOrderUserId, firstLotId, buyerFirstBalance + matchQuantity);
            updateUserLotBalance(existingUserId, secondLotId, sellerSecondBalance + matchQuantity * matchPrice);
        } else {
            double sellerSecondBalance = getUserLotBalance(newOrderUserId, secondLotId);
            double buyerFirstBalance = getUserLotBalance(existingUserId, firstLotId);
            
            updateUserLotBalance(newOrderUserId, secondLotId, sellerSecondBalance + matchQuantity * matchPrice);
            updateUserLotBalance(existingUserId, firstLotId, buyerFirstBalance + matchQuantity);
        }
    
        dbQuery(SafeQuery::deleteOrderById(existingOrderId));
        if (existingQuantity <= matchQuantity) {
            dbQuery(SafeQuery::insertOrder(existingOrderId, existingUserId, pairId, 
                                        matchQuantity, matchPrice, oppositeType, closedTime));
        } else {
            double remainingQuantity = existingQuantity - matchQuantity;
            dbQuery(SafeQuery::insertOrder(existingOrderId, existingUserId, pairId, 
                                        remainingQuantity, existingPrice, oppositeType, ""));
        }
        
        dbQuery(SafeQuery::deleteOrderById(newOrderId));
        if (currentQuantity <= matchQuantity) {
            dbQuery(SafeQuery::insertOrder(newOrderId, newOrderUserId, pairId, 
                                        matchQuantity, matchPrice, type, closedTime));
            break; 
        } else {
            double remainingQuantity = currentQuantity - matchQuantity;
            dbQuery(SafeQuery::insertOrder(newOrderId, newOrderUserId, pairId, 
                                        remainingQuantity, price, type, ""));
        }
    }
}

void Exchange::handleCreateUser(const HttpRequest& req, HttpResponse& res) {
    try {
        json j = json::parse(req.body);
        
        if (!j.contains("username") || !j["username"].is_string()) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "username is required"}}.dump() + "\n");
            return;
        }
        
        string username = j["username"];
        
        if (username.length() > 32) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "username is too long (max 32 characters)"}}.dump() + "\n");
            return;
        }

        if (username.find(',') != string::npos) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "username cannot contain commas"}}.dump() + "\n");
            return;
        }

        string key = generateKey();
        
        string countResult = dbQuery(SafeQuery::selectAllUsers());
        Vector<Map> existingUsers = parseDbResult(countResult);
        int userId = existingUsers.size() + 1;

        string query = SafeQuery::insertUser(userId, username, key);
        string insertResult = dbQuery(query);
        cout << "[DEBUG] User insert result: " << insertResult << endl;

        for (size_t i = 0; i < config.lots.size(); i++) {
            string balanceQuery = SafeQuery::insertUserLot(userId, i + 1, "1000");
            dbQuery(balanceQuery);
        }

        res.setJson(json{{"key", key}}.dump() + "\n");
    } catch (json::exception& e) {
        res.setStatus(400, "Bad Request");
        res.setJson(json{{"error", "Invalid JSON"}}.dump() + "\n");
    }
}

void Exchange::handleCreateOrder(const HttpRequest& req, HttpResponse& res) {
    try {
        json j = json::parse(req.body);
        
        string userKey;
        if (j.contains("key") && j["key"].is_string()) {
            userKey = j["key"];
        }
        if (userKey.empty()) {
            userKey = req.headers.get("X-USER-KEY");
        }
        
        if (userKey.empty()) {
            res.setStatus(401, "Unauthorized");
            res.setJson(json{{"error", "key or X-USER-KEY header is required"}}.dump() + "\n");
            return;
        }

        int userId = getUserIdByKey(userKey);
        if (userId < 0) {
            res.setStatus(401, "Unauthorized");
            res.setJson(json{{"error", "Invalid user key"}}.dump() + "\n");
            return;
        }

        string pairIdStr = j.contains("pair_id") ? j["pair_id"].dump() : "";
        string pairName = j.contains("pair") && j["pair"].is_string() ? j["pair"].get<string>() : "";
        string quantityStr = j.contains("quantity") ? j["quantity"].dump() : "";
        string priceStr = j.contains("price") ? j["price"].dump() : "";
        string type = j.contains("type") && j["type"].is_string() ? j["type"].get<string>() : "";

        if ((pairIdStr.empty() && pairName.empty()) || quantityStr.empty() || priceStr.empty() || type.empty()) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "pair (or pair_id), quantity, price, and type are required"}}.dump() + "\n");
            return;
        }

        int pairId = -1;
        if (!pairIdStr.empty()) {
            pairId = stoi(pairIdStr);
        } else {
            pairId = getPairIdByName(pairName);
        }

        if (pairId < 0) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "Invalid pair"}}.dump() + "\n");
            return;
        }

        double quantity = stod(quantityStr);
        double price = stod(priceStr);

        if (type != "buy" && type != "sell") {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "type must be 'buy' or 'sell'"}}.dump() + "\n");
            return;
        }

        string pairResult = dbQuery(SafeQuery::selectPairById(pairId));
        size_t lineStart = pairResult.find('\n');
        if (lineStart == string::npos) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "Invalid pair_id"}}.dump() + "\n");
            return;
        }
        
        lineStart++;
        string dataLine = pairResult.substr(lineStart);
        size_t lineEnd = dataLine.find('\n');
        if (lineEnd != string::npos) dataLine = dataLine.substr(0, lineEnd);
        
        Vector<string> pairValues;
        stringstream ss(dataLine);
        string val;
        while (getline(ss, val, ',')) {
            size_t start = val.find_first_not_of(" \t");
            size_t end = val.find_last_not_of(" \t");
            if (start != string::npos) {
                pairValues.push_back(val.substr(start, end - start + 1));
            }
        }
        
        if (pairValues.size() < 3) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "Invalid pair data"}}.dump() + "\n");
            return;
        }
        
        int firstLotId = stoi(pairValues[1]);
        int secondLotId = stoi(pairValues[2]);
        
        if (type == "buy") {
            double required = quantity * price;
            double balance = getUserLotBalance(userId, secondLotId);
            if (balance < required) {
                res.setStatus(400, "Bad Request");
                res.setJson(json{{"error", "Insufficient balance"}}.dump() + "\n");
                return;
            }
            updateUserLotBalance(userId, secondLotId, balance - required);
        } else {
            double balance = getUserLotBalance(userId, firstLotId);
            if (balance < quantity) {
                res.setStatus(400, "Bad Request");
                res.setJson(json{{"error", "Insufficient balance"}}.dump() + "\n");
                return;
            }
            updateUserLotBalance(userId, firstLotId, balance - quantity);
        }
        
        string ordersResult = dbQuery(SafeQuery::selectAllOrders());
        Vector<Map> allExistingOrders = parseDbResult(ordersResult);
        int orderId = allExistingOrders.size() + 1;
        
        string orderQuery = SafeQuery::insertOrder(orderId, userId, pairId, quantity, price, type, "");
        string insertResult = dbQuery(orderQuery);
        
        matchOrders(pairId, type, price, userId, orderId);
        
        res.setJson(json{{"order_id", orderId}}.dump() + "\n");
    } catch (json::exception& e) {
        res.setStatus(400, "Bad Request");
        res.setJson(json{{"error", "Invalid JSON"}}.dump() + "\n");
    }
}

void Exchange::handleGetOrders(const HttpRequest& req, HttpResponse& res) {
    string userKey = req.queryParams.get("key");
    if (userKey.empty()) {
        userKey = req.headers.get("X-USER-KEY");
    }
    
    string query;
    if (userKey.empty()) {
        query = SafeQuery::selectAllOrders();
    } else {
        int userId = getUserIdByKey(userKey);
        if (userId < 0) {
            res.setStatus(401, "Unauthorized");
            res.setJson("{\"error\": \"Invalid user key\"}");
            return;
        }
        
        query = SafeQuery::selectOrdersByUser(userId);
    }

    string result;
    try {
        result = dbQuery(query);
    } catch (const exception& e) {
        res.setStatus(500, "Internal Server Error");
        res.setJson("{\"error\": \"Database error\"}");
        return;
    }
    
    Vector<Map> rows = parseDbResult(result);
    
    json orders = json::array();
    
    for (size_t i = 0; i < rows.size(); i++) {
        try {
            json order;
            order["order_id"] = stoi(rows[i].get("order_id"));
            order["pair_id"] = stoi(rows[i].get("pair_id"));
            order["quantity"] = stod(rows[i].get("quantity"));
            order["price"] = stod(rows[i].get("price"));
            order["type"] = rows[i].get("type");
            order["closed"] = rows[i].get("closed");
            orders.push_back(order);
        } catch (const exception& e) {
            cerr << "Error processing row " << i << ": " << e.what() << endl;
        }
    }
    
    res.setJson(orders.dump(2) + "\n");
}


void Exchange::handleDeleteOrder(const HttpRequest& req, HttpResponse& res) {
    try {
        json j = json::parse(req.body);
        
        string userKey;
        if (j.contains("key") && j["key"].is_string()) {
            userKey = j["key"];
        }
        if (userKey.empty()) {
            userKey = req.headers.get("X-USER-KEY");
        }
        
        if (userKey.empty()) {
            res.setStatus(401, "Unauthorized");
            res.setJson(json{{"error", "key or X-USER-KEY header is required"}}.dump() + "\n");
            return;
        }

        int userId = getUserIdByKey(userKey);
        if (userId < 0) {
            res.setStatus(401, "Unauthorized");
            res.setJson(json{{"error", "Invalid user key"}}.dump() + "\n");
            return;
        }
        
        if (!j.contains("order_id")) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "order_id is required"}}.dump() + "\n");
            return;
        }

        int orderId = j["order_id"];
        
        string orderResult = dbQuery(SafeQuery::selectOrderByIdAndUser(orderId, userId));
        Vector<Map> orderRows = parseDbResult(orderResult);
        if (orderRows.empty()) {
            res.setStatus(404, "Not Found");
            res.setJson(json{{"error", "Order not found or does not belong to user"}}.dump() + "\n");
            return;
        }
        
        Map& orderRow = orderRows[0];
        if (!orderRow.get("closed").empty()) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "Order is already closed"}}.dump() + "\n");
            return;
        }
        
        int pairId = stoi(orderRow.get("pair_id"));
        double quantity = stod(orderRow.get("quantity"));
        double price = stod(orderRow.get("price"));
        string type = orderRow.get("type");
        
        string pairResult = dbQuery(SafeQuery::selectPairById(pairId));
        Vector<Map> pairRows = parseDbResult(pairResult);
        
        if (!pairRows.empty()) {
            int firstLotId = stoi(pairRows[0].get("first_lot_id"));
            int secondLotId = stoi(pairRows[0].get("second_lot_id"));
            
            if (type == "buy") {
                double refund = quantity * price;
                double balance = getUserLotBalance(userId, secondLotId);
                updateUserLotBalance(userId, secondLotId, balance + refund);
            } else {
                double balance = getUserLotBalance(userId, firstLotId);
                updateUserLotBalance(userId, firstLotId, balance + quantity);
            }
        }

        dbQuery(SafeQuery::deleteOrderById(orderId));
        
        time_t now = time(nullptr);
        string updateQuery = SafeQuery::insertOrder(orderId, userId, pairId, quantity, price, type, to_string(now));
        dbQuery(updateQuery);

        res.setJson(json{{"status", "success"}}.dump() + "\n");
        
    } catch (json::exception& e) {
        res.setStatus(400, "Bad Request");
        res.setJson(json{{"error", "Invalid JSON"}}.dump() + "\n");
    }
}


void Exchange::handleGetLots(const HttpRequest& req, HttpResponse& res) {
    (void)req;
    
    string result;
    try {
        result = dbQuery(SafeQuery::selectAllLots());
    } catch (const exception& e) {
        res.setStatus(500, "Internal Server Error");
        res.setJson(json{{"error", "Database error"}}.dump() + "\n");
        return;
    }
    
    Vector<Map> rows = parseDbResult(result);
    json lots = json::array();
    
    for (size_t i = 0; i < rows.size(); i++) {
        json lot;
        lot["lot_id"] = stoi(rows[i].get("lot_id"));
        lot["name"] = rows[i].get("name");
        lots.push_back(lot);
    }
    
    res.setJson(lots.dump(2) + "\n");
}

void Exchange::handleGetPairs(const HttpRequest& req, HttpResponse& res) {
    (void)req;
    
    string result;
    try {
        result = dbQuery(SafeQuery::selectAllPairs());
    } catch (const exception& e) {
        res.setStatus(500, "Internal Server Error");
        res.setJson(json{{"error", "Database error"}}.dump() + "\n");
        return;
    }
    
    Vector<Map> rows = parseDbResult(result);
    json pairs = json::array();
    
    for (size_t i = 0; i < rows.size(); i++) {
        try {
            json pair;
            pair["pair_id"] = stoi(rows[i].get("pair_id"));
            pair["sale_lot_id"] = stoi(rows[i].get("first_lot_id"));
            pair["buy_lot_id"] = stoi(rows[i].get("second_lot_id"));
            pairs.push_back(pair);
        } catch (const exception& e) {
            continue;
        }
    }
    
    res.setJson(pairs.dump(2) + "\n");
}

void Exchange::handleGetBalance(const HttpRequest& req, HttpResponse& res) {
    string userKey = req.queryParams.get("key");
    if (userKey.empty()) {
        userKey = req.headers.get("X-USER-KEY");
    }
    
    if (userKey.empty()) {
        res.setStatus(401, "Unauthorized");
        res.setJson(json{{"error", "key parameter or X-USER-KEY header is required"}}.dump() + "\n");
        return;
    }

    int userId = getUserIdByKey(userKey);
    if (userId < 0) {
        res.setStatus(401, "Unauthorized");
        res.setJson(json{{"error", "Invalid user key"}}.dump() + "\n");
        return;
    }

    string result;
    try {
        result = dbQuery(SafeQuery::selectAllUserLots(userId));
    } catch (const exception& e) {
        res.setStatus(500, "Internal Server Error");
        res.setJson(json{{"error", "Database error"}}.dump() + "\n");
        return;
    }
    
    Vector<Map> rows = parseDbResult(result);
    json balances = json::array();
    
    for (size_t i = 0; i < rows.size(); i++) {
        try {
            int lotId = stoi(rows[i].get("lot_id"));
            string lotName = getLotNameById(lotId);
            double quantity = stod(rows[i].get("quantity"));
            
            json balance;
            balance["lot_id"] = lotId;
            balance["name"] = lotName;
            balance["quantity"] = quantity;
            balances.push_back(balance);
        } catch (const exception& e) {
            continue;
        }
    }
    
    res.setJson(balances.dump(2) + "\n");
}



void Exchange::handleUpdateBalance(const HttpRequest& req, HttpResponse& res) {
    try {
        json j = json::parse(req.body);
        
        string userKey = req.queryParams.get("key");
        if (userKey.empty()) {
            userKey = req.headers.get("X-USER-KEY");
        }
        
        if (!j.contains("lot") || !j.contains("amount")) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "lot and amount are required"}}.dump() + "\n");
            return;
        }
        
        string lotName = j["lot"];
        double amount = j["amount"];

        if (userKey.empty()) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "key parameter or X-USER-KEY header is required"}}.dump() + "\n");
            return;
        }

        int userId = getUserIdByKey(userKey);
        if (userId < 0) {
            res.setStatus(401, "Unauthorized");
            res.setJson(json{{"error", "Invalid user key"}}.dump() + "\n");
            return;
        }

        int lotId = getLotIdByName(lotName);
        if (lotId < 0) {
            res.setStatus(400, "Bad Request");
            res.setJson(json{{"error", "Invalid lot name"}}.dump() + "\n");
            return;
        }

        double currentBalance = getUserLotBalance(userId, lotId);
        double newBalance = currentBalance + amount;
        updateUserLotBalance(userId, lotId, newBalance);

        json response;
        response["status"] = "success";
        response["new_balance"] = newBalance;
        res.setJson(response.dump() + "\n");
    } catch (json::exception& e) {
        res.setStatus(400, "Bad Request");
        res.setJson(json{{"error", "Invalid JSON"}}.dump() + "\n");
    }
}

int Exchange::getLotIdByName(const string& name) {
    string result = dbQuery(SafeQuery::selectLotByName(name));
    Vector<Map> rows = parseDbResult(result);
    if (rows.empty()) return -1;
    
    string idStr = rows[0].get("lot_id");
    if (idStr.empty()) return -1;
    return stoi(idStr);
}

string Exchange::getLotNameById(int lotId) {
    string result = dbQuery(SafeQuery::selectLotById(lotId));
    Vector<Map> rows = parseDbResult(result);
    if (rows.empty()) return "";
    
    return rows[0].get("name");
}

int Exchange::getPairIdByName(const string& name) {
    size_t slashPos = name.find('/');
    if (slashPos == string::npos) return -1;
    
    string firstLot = name.substr(0, slashPos);
    string secondLot = name.substr(slashPos + 1);
    
    int id1 = getLotIdByName(firstLot);
    int id2 = id1 >= 0 ? getLotIdByName(secondLot) : -1;
    
    if (id1 < 0 || id2 < 0) return -1;
    
    string result = dbQuery(SafeQuery::selectPairByLots(id1, id2));
    
    Vector<Map> rows = parseDbResult(result);
    if (rows.empty()) return -1;
    
    string idStr = rows[0].get("pair_id");
    if (idStr.empty()) return -1;
    return stoi(idStr);
}

Vector<Map> Exchange::parseDbResult(const string& result) {
    Vector<Map> rows;
    size_t pos = result.find('\n');
    if (pos == string::npos) return rows;
    
    
    string headerLine = result.substr(0, pos);
    Vector<string> columns;
    size_t colStart = 0;
    while (colStart < headerLine.length()) {
        size_t colEnd = headerLine.find(',', colStart);
        if (colEnd == string::npos) colEnd = headerLine.length();
        string col = headerLine.substr(colStart, colEnd - colStart);
        
        size_t start = col.find_first_not_of(" \t\r\n");
        size_t end = col.find_last_not_of(" \t\r\n");
        if (start != string::npos && end != string::npos) {
            columns.push_back(col.substr(start, end - start + 1));
        }
        colStart = colEnd + 1;
    }
    
    pos++; 
    while (pos < result.length()) {
        size_t lineEnd = result.find('\n', pos);
        if (lineEnd == string::npos) lineEnd = result.length();
        
        string line = result.substr(pos, lineEnd - pos);
        
        if (!line.empty() && line.back() == '\r') line.pop_back();
        
        if (!line.empty()) {
            Map row;
            size_t valStart = 0;
            for (size_t i = 0; i < columns.size() && valStart < line.length(); i++) {
                size_t valEnd = line.find(',', valStart);
                if (valEnd == string::npos) valEnd = line.length();
                string value = line.substr(valStart, valEnd - valStart);
                
                size_t start = value.find_first_not_of(" \t\r\n");
                size_t end = value.find_last_not_of(" \t\r\n");
                if (start != string::npos && end != string::npos) {
                    row[columns[i]] = value.substr(start, end - start + 1);
                } else {
                    row[columns[i]] = "";
                }
                valStart = valEnd + 1;
            }
            rows.push_back(row);
        }
        pos = lineEnd + 1;
    }
    return rows;
}