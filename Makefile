CXX = g++
CXXFLAGS = -std=c++17 -Wall -g -O2 -I. -I/home/kzh/build/release-install-cpp11/include
LDFLAGS = -L/home/kzh/build/release-install-cpp11/lib -lmuduo_net -lmuduo_base -ljsoncpp -lpthread -lrt

# 自动查找所有 .cpp 文件
SOURCES = $(wildcard *.cpp)
# 生成对应的目标文件
TARGETS = $(SOURCES:.cpp=)

.PHONY: all clean

all: $(TARGETS)

# 模式规则：每个目标文件依赖同名的 .cpp 文件
%: %.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(TARGETS)