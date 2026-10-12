main:main.cc
	g++ -o $@ $^ -std=c++17 -lcpr -lelasticlient -lspdlog -lfmt -lgflags -ljsoncpp -g
.PHONY:clean
clean:
	rm -rf main