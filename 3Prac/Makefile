CXX = g++

CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude -g

LDFLAGS = -pthread

SRCDIR = src
INCDIR = include
OBJDIR = obj

DB_SRCS = $(SRCDIR)/Database.cpp $(SRCDIR)/FileManager.cpp $(SRCDIR)/Map.cpp \
          $(SRCDIR)/Server.cpp $(SRCDIR)/SQLParser.cpp $(SRCDIR)/Table.cpp $(SRCDIR)/Utils.cpp

DB_OBJS = $(patsubst $(SRCDIR)/%.cpp, $(OBJDIR)/%.o, $(DB_SRCS))

EXCHANGE_SRCS = $(SRCDIR)/Exchange.cpp $(SRCDIR)/HttpServer.cpp $(SRCDIR)/Map.cpp $(SRCDIR)/Utils.cpp $(SRCDIR)/SafeQuery.cpp

EXCHANGE_OBJS = $(patsubst $(SRCDIR)/%.cpp, $(OBJDIR)/%.o, $(EXCHANGE_SRCS))

DB_SERVER_TARGET = dbms
EXCHANGE_TARGET = exchange_app
CLIENT_TARGET = client

CLIENT_SRC = client.cpp
DB_MAIN_SRC = src/main.cpp
EXCHANGE_MAIN_SRC = exchange_main.cpp


.PHONY: all clean

all: $(DB_SERVER_TARGET) $(EXCHANGE_TARGET) $(CLIENT_TARGET)

$(DB_SERVER_TARGET): $(DB_OBJS) $(OBJDIR)/main.o
	@echo "Linking database server..."
	$(CXX) $(DB_OBJS) $(OBJDIR)/main.o -o $@ $(LDFLAGS)
	@echo "Database server built successfully!"

$(OBJDIR)/main.o: $(DB_MAIN_SRC)
	@mkdir -p $(OBJDIR)
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(EXCHANGE_TARGET): $(EXCHANGE_OBJS) $(OBJDIR)/exchange_main.o
	@echo "Linking exchange..."
	$(CXX) $(EXCHANGE_OBJS) $(OBJDIR)/exchange_main.o -o $@ $(LDFLAGS)
	@echo "Exchange built successfully!"

$(OBJDIR)/exchange_main.o: $(EXCHANGE_MAIN_SRC)
	@mkdir -p $(OBJDIR)
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(CLIENT_TARGET): $(CLIENT_SRC)
	@echo "Compiling client..."
	$(CXX) $(CXXFLAGS) $< -o $@
	@echo "Client built successfully!"

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(OBJDIR)
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	@echo "Cleaning up..."
	rm -rf $(OBJDIR) $(DB_SERVER_TARGET) $(EXCHANGE_TARGET) $(CLIENT_TARGET)
	@echo "Clean finished."