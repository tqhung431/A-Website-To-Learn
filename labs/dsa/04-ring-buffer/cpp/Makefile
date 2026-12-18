NAME := ring
SRCS := ring.cpp
LDLIBS := -pthread
include ../../common/lab-cpp.mk


.PHONY: tsan
# ThreadSanitizer cannot be combined with AddressSanitizer: separate build.
tsan: tests/test_ring.cpp $(SRC_DIR)/ring.cpp ring.hpp
	@mkdir -p build
	$(CXX) $(CXXSTD) $(CXXFLAGS) -fsanitize=thread $(CPPFLAGS) -o build/test_ring_tsan$(TAG) tests/test_ring.cpp $(SRC_DIR)/ring.cpp -pthread
	./build/test_ring_tsan$(TAG)
