# selectserver:Main.cc
# 	g++ -o $@ $^ -std=c++17
# .PHONY:clean
# clean:
# 	rm -rf selectserver

.PHONY:all
all:tcpserver tcpclient

tcpclient:TcpClient.cc
	g++ -o $@ $^ -std=c++17
tcpserver:TcpServer.cc
	g++ -o $@ $^ -std=c++17

.PHONY:clean
clean:
	rm -rf tcpserver tcpclient
