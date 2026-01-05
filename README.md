# Проект Криптобиржа
Для запуска:
- Ввести make
- Запустить базу данных ./dbms
- Запустить биржу ./exchange

Теперь можно вводить команды, например:
- curl -X POST http://localhost:8081/user -d '{"username": "AllMight"}'
- curl http://localhost:8081/lot
- curl http://localhost:8081/pair
- curl -H "X-USER-KEY: <KEY>" http://localhost:8081/balance
- curl -X POST http://localhost:8081/order -H "X-USER-KEY: <KEY>" -d '{"pair_id": 7, "quantity": 0.01, "price": 30000, "type": "buy"}'
- curl http://localhost:8081/order
- curl -H "X-USER-KEY: <KEY>" http://localhost:8081/order
- curl -X DELETE http://localhost:8081/order -H "X-USER-KEY: <KEY>" -d '{"order_id": 1}'
