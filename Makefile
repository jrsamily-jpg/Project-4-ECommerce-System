CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pedantic
.PHONY: all test demo bench clean
all: store
store: main.cpp commands.cpp commands.h store.h structures.h
	$(CXX) $(CXXFLAGS) main.cpp commands.cpp -o store
benchmark: benchmark.cpp structures.h
	$(CXX) $(CXXFLAGS) benchmark.cpp -o benchmark
bench: benchmark
	./benchmark
demo: store
	./store < tests/demo.in
test: store
	./store --empty < tests/edge.in | diff -u tests/edge.expected -
	./store < tests/demo.in | diff -u tests/demo.expected -
clean:
	$(RM) store benchmark dashboard

dashboard: dashboard.cpp snapshot.h commands.cpp commands.h store.h structures.h
	$(CXX) $(CXXFLAGS) dashboard.cpp commands.cpp -lsqlite3 -o dashboard
serve: dashboard
	./dashboard
.PHONY: serve dashboard-test
dashboard-test: dashboard
	python3 tests/dashboard_test.py
