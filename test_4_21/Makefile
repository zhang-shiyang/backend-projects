.PHONY:all
all:client reactorserver

reactorserver:Main.cc
	g++ -o $@ $^ -ljsoncpp -std=c++17
client:Client.cc
	g++ -o $@ $^ -ljsoncpp -std=c++17

.PHONY:clean
clean:
	rm -f reactorserver client

