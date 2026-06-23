CFLAG= -std=c++11 -I ../../../third/build/release-install-cpp11/include/
LFLAG= -L ../../../third/build/release-install-cpp11/lib -ljsoncpp -lmuduo_net -lmuduo_base -pthread 
all:server publish_client subscribe_client 
server:server.cpp
	g++ $(CFLAG) $^ -o $@ $(LFLAG)
publish_client:publish_client.cpp
	g++ $(CFLAG) $^ -o $@ $(LFLAG)
subscribe_client:subscribe_client.cpp
	g++ $(CFLAG) $^ -o $@ $(LFLAG)

.PHONY:clean
clean:
	rm -rf server publish_client subscribe_client