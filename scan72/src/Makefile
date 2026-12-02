
# files

EXE = scan

# 72-square port: no opening book and no bitbases (book_stub.cpp, bb_stub.cpp); material eval (eval.cpp)
OBJS = bb_stub.o bit.o book_stub.o common.o dxp.o eval.o nnet.o \
       fen.o game.o gen.o hash.o hub.o libmy.o list.o main.o move.o pos.o \
       score.o search.o socket.o sort.o thread.o tt.o util.o var.o

# rules

all: $(EXE)

clean:
	$(RM) $(OBJS) .depend # keep exe

# general

CXX      = g++ # or clang++
CXXFLAGS = -pthread
LDFLAGS  = -pthread

# C++

CXXFLAGS += -std=c++14 -fno-rtti

# optimisation

CXXFLAGS += -O2 -mpopcnt -mbmi2
LDFLAGS  += -O2

CXXFLAGS += -flto
LDFLAGS  += -flto

# debug

CXXFLAGS += -DNDEBUG

# dependencies

$(EXE): $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)

.depend:
	$(CXX) $(CXXFLAGS) -MM $(OBJS:.o=.cpp) > $@

include .depend

