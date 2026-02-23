.PHONY:all
all:udpserver udpclient

udpclient:UdpClient.cc
	g++ -o $@ $^ -std=c++17
udpserver:UdpServer.cc
	g++ -o $@ $^ -std=c++17

.PHONY:clean
clean:
	rm -rf udpserver clientserver
