CXX= g++
SOURCE=oscillator.o sine.o main.o saw.o square.o tripleosc.o synthesizer.o fmosc.o melodygenerator.o
TARGET=synth

ifeq ($(OS),Windows_NT)
# Windows: JACK2 installer puts the headers and library in Program Files
JACKDIR = C:/Program Files/JACK2
CXXFLAGS = -I"$(JACKDIR)/include" -Wall -std=c++17
# -static so synth.exe does not need the MinGW dlls, jack itself stays a dll
LDFLAGS= -static "$(JACKDIR)/lib/libjack64.dll.a"
RM = del /Q
else
CXXFLAGS = -I/usr/local/include -Wall -std=c++17
LDFLAGS= -L/usr/local/lib -ljack
RM = rm -f
endif

all: clean synth

$(TARGET) : $(SOURCE)
	$(CXX) -o $@ $(SOURCE) $(LDFLAGS)

.cpp.o:
	$(CXX) -c $< $(CXXFLAGS)

clean:
	-$(RM) $(TARGET) $(TARGET).exe *.o
