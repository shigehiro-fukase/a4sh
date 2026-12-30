RM = rm -rf

INCLUDES += -Iinclude
INCLUDES += -Isrc
INCLUDES += -Iexternal/include
INCLUDES += -Iexternal/include/antlr4-runtime

CXXFLAGS += -O2
CXXFLAGS += -std=c++17
CXXFLAGS += $(INCLUDES)

LIBS += -lantlr4-runtime
LIBS += external/lib/libedit.a
LIBS += -llinenoise
LIBS += -lreplxx
LIBS += -lncurses

LDFLAGS += -Llib
LDFLAGS += -Lexternal/lib
#LDFLAGS += -Wl,-Bstatic 

SRCS += $(wildcard src/*.cpp)
OBJS = $(SRCS:.cpp=.o)
TARGET = a4sh

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LIBS)

src/%.o : src/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	$(RM) $(OBJS)

distclean: clean
	$(RM) $(TARGET)

