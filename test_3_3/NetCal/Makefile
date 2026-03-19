# .PHONY:all
# all:test

# tcpclient:TcpClient.cc
# 	g++ -o $@ $^ -std=c++17
# tcpserver:TcpServer.cc
# 	g++ -o $@ $^ -std=c++17 -lpthread
test:test.cpp
	g++ -o $@ $^ -std=c++17

.PHONY:clean
clean:
	rm -rf tcpclient tcpserver
	