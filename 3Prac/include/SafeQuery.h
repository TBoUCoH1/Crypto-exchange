#ifndef SAFEQUERY_H
#define SAFEQUERY_H

#include <string>
#include <ctime>
#include "Utils.h"

class SafeQuery {
public:    
    static std::string selectAllUsers();
    static std::string selectUserByKey(const std::string& key);
    
    static std::string selectAllLots();
    static std::string selectLotById(int lotId);
    static std::string selectLotByName(const std::string& name);
    
    static std::string selectAllPairs();
    static std::string selectPairById(int pairId);
    static std::string selectPairByLots(int firstLotId, int secondLotId);
    
    static std::string selectAllOrders();
    static std::string selectOrderById(int orderId);
    static std::string selectOrderByIdAndUser(int orderId, int userId);
    static std::string selectOrdersByUser(int userId);
    static std::string selectOpenOrdersByPairAndType(int pairId, const std::string& type);
    
    static std::string selectAllUserLots(int userId);
    static std::string selectUserLot(int userId, int lotId);
    
    static std::string insertUser(int userId, const std::string& username, const std::string& key);
    static std::string insertLot(int lotId, const std::string& name);
    static std::string insertPair(int pairId, int firstLotId, int secondLotId);
    static std::string insertOrder(int orderId, int userId, int pairId, double quantity, 
                                   double price, const std::string& type, const std::string& closed);
    static std::string insertUserLot(int userId, int lotId, double quantity);
    static std::string insertUserLot(int userId, int lotId, const std::string& quantity);
    
    static std::string deleteOrderById(int orderId);
    static std::string deleteUserLot(int userId, int lotId);

    static std::string selectOrderByIdAndUserForUpdate(int orderId, int userId) {
        return "SELECT * FROM orders WHERE id=" + std::to_string(orderId) + 
            " AND user_id=" + std::to_string(userId) + " FOR UPDATE";
    }
    static std::string updateOrderStatus(int orderId, const std::string& status, time_t closedAt) {
        return "UPDATE orders SET status='" + status + 
            "', closed_at=" + std::to_string(closedAt) + 
            " WHERE id=" + std::to_string(orderId);
    }


};

#endif
