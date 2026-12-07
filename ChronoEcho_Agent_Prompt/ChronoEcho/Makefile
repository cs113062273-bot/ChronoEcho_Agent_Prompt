# CHRONO ECHO 建置檔（MSYS2 UCRT64 + Allegro 5）
#   make          編譯遊戲 → ChronoEcho.exe
#   make test     編譯並執行單元測試
#   make clean    刪除編譯產物
#   make dist     把執行需要的 DLL 複製到資料夾（可以直接雙擊執行）
#   make check    開啟 libstdc++ 邊界檢查（_GLIBCXX_ASSERTIONS）編譯並跑完整自動巡覽
#                 （MinGW 的 GCC 沒有 AddressSanitizer，用這個替代檢查 vector/deque 越界）

CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter -MMD -MP
LIBS     := $(shell pkg-config --libs allegro-5 allegro_main-5 allegro_primitives-5 allegro_font-5 \
              allegro_ttf-5 allegro_audio-5 allegro_acodec-5 allegro_image-5)
INCLUDES := $(shell pkg-config --cflags allegro-5)

SRC  := $(wildcard src/*.cpp)
OBJ  := $(patsubst src/%.cpp,build/%.o,$(SRC))
# 測試只連結不需要畫面的邏輯模組
TEST_SRC := tests/tests.cpp src/Progress.cpp src/Items.cpp src/TileMap.cpp src/Lang.cpp
TEST_OBJ := $(patsubst %.cpp,build/%.o,$(notdir $(TEST_SRC)))

all: ChronoEcho.exe

ChronoEcho.exe: $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LIBS)

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

build/tests.o: tests/tests.cpp | build
	$(CXX) $(CXXFLAGS) -Isrc -c $< -o $@

build:
	mkdir -p build

tests.exe: build/tests.o build/Progress.o build/Items.o build/TileMap.o build/Lang.o
	$(CXX) $^ -o $@

test: tests.exe
	./tests.exe

dist: ChronoEcho.exe
	ldd ChronoEcho.exe | grep -i ucrt64 | awk '{print $$3}' | sort -u | xargs -I{} cp {} .

check:
	$(CXX) -std=c++17 -O1 -g -D_GLIBCXX_ASSERTIONS $(INCLUDES) src/*.cpp -o ChronoEcho_check.exe $(LIBS)
	$(CXX) -std=c++17 -O1 -g -D_GLIBCXX_DEBUG -Isrc $(filter-out tests/tests.cpp,$(TEST_SRC)) tests/tests.cpp -o tests_check.exe
	./tests_check.exe
	./ChronoEcho_check.exe --shots

clean:
	rm -rf build ChronoEcho.exe tests.exe ChronoEcho_check.exe tests_check.exe

-include $(OBJ:.o=.d)

.PHONY: all test clean dist check
