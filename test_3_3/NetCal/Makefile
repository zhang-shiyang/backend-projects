.PHONY:all
all:server_netcal client_netcal

server_netcal:main.cc
	g++ -o $@ $^ -std=c++17 -ljsoncpp -static -lpthread
client_netcal:TcpClient.cc
	g++ -o $@ $^ -std=c++17 -ljsoncpp -static -lpthread

.PHONY:output
output:
	@mkdir output  
	@mkdir -p output/bin   
	@mkdir -p output/conf  
	@mkdir -p output/log   
	@cp server_netcal output/bin
	@cp client_netcal output/bin
	@cp test.conf output/conf 
	@cp install.sh output/ 
	@cp uninstall.sh output/
	@tar czf output.tgz output

.PHONY:clean
clean:
	rm -rf server_netcal client_netcal output output.tgz
	