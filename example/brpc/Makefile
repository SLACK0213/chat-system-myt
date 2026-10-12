all:server client
server:server.cc main.pb.cc
	g++ -o $@ $^ -lbrpc -lgflags -lssl -lcrypto -lprotobuf -lleveldb
client:client.cc main.pb.cc
	g++ -o $@ $^ -lbrpc -lgflags -lssl -lcrypto -lprotobuf -lleveldb