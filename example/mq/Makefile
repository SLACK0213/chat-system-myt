all: publish consume
publish:publish.cc
	g++ -o $@ $^ -std=c++17 -lamqpcpp -lev
consume:consume.cc
	g++ -o $@ $^ -std=c++17 -lamqpcpp -lev