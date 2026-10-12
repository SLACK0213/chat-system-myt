all: publish consume
publish:publish.cc
	g++ -o $@ $^ -std=c++17 -lamqpcpp -lev -lfmt -lspdlog -lgflags -g
consume:consume.cc
	g++ -o $@ $^ -std=c++17 -lamqpcpp -lev -lfmt -lspdlog -lgflags
.PHONY:clean
clean:
	rm -rf publish consume