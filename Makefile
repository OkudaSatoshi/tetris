# コンパイラ
CXX = g++

# 実行ファイル名
TARGET = tetris

# ソースファイル
SOURCES = src/main.cpp

# オブジェクトファイル
OBJECTS = $(SOURCES:.cpp=.o)

# インクルードパス (-I<directory>)
CPPFLAGS = -I./include

# ライブラリパス (-L<directory>)
LDFLAGS = -L./lib

# リンクするライブラリ (-l<library>)
LDLIBS = -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio

# コンパイルフラグ
CXXFLAGS = -Wall -std=c++17

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
