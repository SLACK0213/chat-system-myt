CFLAGS=-I ../../../odb/ -I ./ -I ../../../common
main:main.cc message-odb.cxx
	c++ -o $@ $^ ${CFLAGS} -lodb-mysql -lodb -lodb-boost -lspdlog -lfmt -lgflags