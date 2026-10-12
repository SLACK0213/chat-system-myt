all:discovery registry
discovery:discovery.cc main.pb.cc
	g++ -o $@ $^ -std=c++17 -lspdlog -lgflags -lfmt -letcd-cpp-api -lcpprest -lbrpc -lssl -lcrypto -lprotobuf -lleveldb
registry:registry.cc main.pb.cc
	g++ -o $@ $^ -std=c++17 -lspdlog -lgflags -lfmt -letcd-cpp-api -lcpprest -lbrpc -lssl -lcrypto -lprotobuf -lleveldb
.PHONY:clean
clean:
	rm -rf discovery registry