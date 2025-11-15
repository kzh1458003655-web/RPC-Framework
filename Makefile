CXX = g++
CXXFLAGS = -std=c++17 -Wall -g -O2 -I./src -I/home/kzh/build/release-install-cpp11/include
LDFLAGS = -L/home/kzh/build/release-install-cpp11/lib -lmuduo_net -lmuduo_base -ljsoncpp -lpthread -lrt

# 自动查找 examples 目录下的所有 .cpp 文件
EXAMPLE_SOURCES = $(wildcard examples/*.cpp)
# 生成对应的目标文件（去掉 examples/ 前缀和 .cpp 后缀）
TARGETS = $(notdir $(EXAMPLE_SOURCES:.cpp=))

.PHONY: all clean

all: $(TARGETS)

# 模式规则：每个目标文件依赖 examples 目录下的同名 .cpp 文件
%: examples/%.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(TARGETS)