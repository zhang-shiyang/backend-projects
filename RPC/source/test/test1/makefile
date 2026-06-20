CFLAG= -std=c++11 -I ../../../third/build/release-install-cpp11/include/
LFLAG= -L ../../../third/build/release-install-cpp11/lib -ljsoncpp -lmuduo_net -lmuduo_base -pthread 
all:server client
server:test_server.cpp
	g++ $(CFLAG) $^ -o $@ $(LFLAG)
client:test_client.cpp
	g++ $(CFLAG) $^ -o $@ $(LFLAG)

.PHONY:clean
clean:
	rm -rf server client