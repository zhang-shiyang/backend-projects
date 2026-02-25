.PHONY:all
all:udpserver udpclient

udpclient:UdpClient.cc
	g++ -o $@ $^ -std=c++17 -lpthread
udpserver:UdpServer.cc
	g++ -o $@ $^ -std=c++17 -lpthread

.PHONY:clean
clean:
	rm -rf udpserver clientserver
