# Tests of app.cpp on the computer: make -C tools/native-tests

ROOT := ../..
BUILD := $(ROOT)/built/native-tests

.PHONY: test
test: $(BUILD)/test_app
	$<

$(BUILD)/test_app: test_app.cpp $(ROOT)/app.cpp $(wildcard stubs/*.h $(ROOT)/*.h) Makefile
	@mkdir -p $(BUILD)
	$(CXX) -std=c++17 -g -Wall -fsanitize=address,undefined -Istubs -I$(ROOT) test_app.cpp $(ROOT)/app.cpp -o $@
