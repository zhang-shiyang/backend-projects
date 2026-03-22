.PHONY:all
all:ServerNetCald client_netcal

ServerNetCald:main.cc
	g++ -o $@ $^ -std=c++17 -ljsoncpp -static -lpthread
client_netcal:TcpClient.cc
	g++ -o $@ $^ -std=c++17 -ljsoncpp -static -lpthread

.PHONY:output
output:
	@mkdir output  
	@mkdir -p output/bin   #二进制文件目录
	@mkdir -p output/conf  #配置文件目录
	@mkdir -p output/log   #日志文件目录
	@cp ServerNetCald output/bin
	@cp client_netcal output/bin
	@cp test.conf output/conf 
	@cp install.sh output/ 
	@cp uninstall.sh output/
	@tar czf output.tgz output

.PHONY:clean
clean:
	rm -rf ServerNetCald client_netcal output output.tgz
	