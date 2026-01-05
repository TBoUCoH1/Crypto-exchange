#include "SafeQuery.h"

using namespace std;

string SafeQuery::selectAllUsers() {
    return "SELECT * FROM user";
}

string SafeQuery::selectUserByKey(const string& key) {
    return "SELECT * FROM user WHERE key = " + SqlSecurity::escapeString(key);
}

string SafeQuery::selectAllLots() {
    return "SELECT * FROM lot";
}

string SafeQuery::selectLotById(int lotId) {
    return "SELECT * FROM lot WHERE lot_id = " + SqlSecurity::escapeNumber(lotId);
}

string SafeQuery::selectLotByName(const string& name) {
    return "SELECT * FROM lot WHERE name = " + SqlSecurity::escapeString(name);
}

string SafeQuery::selectAllPairs() {
    return "SELECT * FROM pair";
}

string SafeQuery::selectPairById(int pairId) {
    return "SELECT * FROM pair WHERE pair_id = " + SqlSecurity::escapeNumber(pairId);
}

string SafeQuery::selectPairByLots(int firstLotId, int secondLotId) {
    return "SELECT * FROM pair WHERE first_lot_id = " + SqlSecurity::escapeNumber(firstLotId) + 
           " AND second_lot_id = " + SqlSecurity::escapeNumber(secondLotId);
}

string SafeQuery::selectAllOrders() {
    return "SELECT * FROM order";
}

string SafeQuery::selectOrderById(int orderId) {
    return "SELECT * FROM order WHERE order_id = " + SqlSecurity::escapeNumber(orderId);
}

string SafeQuery::selectOrderByIdAndUser(int orderId, int userId) {
    return "SELECT * FROM order WHERE order_id = " + SqlSecurity::escapeNumber(orderId) + 
           " AND user_id = " + SqlSecurity::escapeNumber(userId);
}

string SafeQuery::selectOrdersByUser(int userId) {
    return "SELECT * FROM order WHERE user_id = " + SqlSecurity::escapeNumber(userId);
}

string SafeQuery::selectOpenOrdersByPairAndType(int pairId, const string& type) {
    return "SELECT * FROM order WHERE pair_id = " + SqlSecurity::escapeNumber(pairId) + 
           " AND type = " + SqlSecurity::escapeString(type) + " AND closed = ''";
}

string SafeQuery::selectAllUserLots(int userId) {
    return "SELECT * FROM user_lot WHERE user_id = " + SqlSecurity::escapeNumber(userId);
}

string SafeQuery::selectUserLot(int userId, int lotId) {
    return "SELECT * FROM user_lot WHERE user_id = " + SqlSecurity::escapeNumber(userId) + 
           " AND lot_id = " + SqlSecurity::escapeNumber(lotId);
}



string SafeQuery::insertUser(int userId, const string& username, const string& key) {
    return "INSERT INTO user VALUES (" + 
           SqlSecurity::escapeNumber(userId) + ", " +
           SqlSecurity::escapeString(username) + ", " +
           SqlSecurity::escapeString(key) + ")";
}

string SafeQuery::insertLot(int lotId, const string& name) {
    return "INSERT INTO lot VALUES (" + 
           SqlSecurity::escapeNumber(lotId) + ", " +
           SqlSecurity::escapeString(name) + ")";
}

string SafeQuery::insertPair(int pairId, int firstLotId, int secondLotId) {
    return "INSERT INTO pair VALUES (" + 
           SqlSecurity::escapeNumber(pairId) + ", " +
           SqlSecurity::escapeNumber(firstLotId) + ", " +
           SqlSecurity::escapeNumber(secondLotId) + ")";
}

string SafeQuery::insertOrder(int orderId, int userId, int pairId, double quantity, 
                              double price, const string& type, const string& closed) {
    return "INSERT INTO order VALUES (" + 
           SqlSecurity::escapeNumber(orderId) + ", " +
           SqlSecurity::escapeNumber(userId) + ", " +
           SqlSecurity::escapeNumber(pairId) + ", " +
           SqlSecurity::escapeNumber(quantity) + ", " +
           SqlSecurity::escapeNumber(price) + ", " +
           SqlSecurity::escapeString(type) + ", " +
           SqlSecurity::escapeString(closed) + ")";
}

string SafeQuery::insertUserLot(int userId, int lotId, double quantity) {
    return "INSERT INTO user_lot VALUES (" + 
           SqlSecurity::escapeNumber(userId) + ", " +
           SqlSecurity::escapeNumber(lotId) + ", " +
           SqlSecurity::escapeNumber(quantity) + ")";
}

string SafeQuery::insertUserLot(int userId, int lotId, const string& quantity) {
    return "INSERT INTO user_lot VALUES (" + 
           SqlSecurity::escapeNumber(userId) + ", " +
           SqlSecurity::escapeNumber(lotId) + ", " +
           SqlSecurity::escapeString(quantity) + ")";
}

string SafeQuery::deleteOrderById(int orderId) {
    return "DELETE FROM order WHERE order_id = " + SqlSecurity::escapeNumber(orderId);
}

string SafeQuery::deleteUserLot(int userId, int lotId) {
    return "DELETE FROM user_lot WHERE user_id = " + SqlSecurity::escapeNumber(userId) + 
           " AND lot_id = " + SqlSecurity::escapeNumber(lotId);
}
