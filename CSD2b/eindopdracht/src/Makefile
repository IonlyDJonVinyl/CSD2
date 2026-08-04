CXX= g++
CXXFLAGS = -I/usr/local/include -Wall -std=c++17
# CoreAudio is used for the output, see audio_module.h
LDFLAGS= -framework AudioToolbox -framework CoreFoundation
SOURCE=oscillator.o sine.o main.o saw.o square.o tripleosc.o synthesizer.o modulator.o fmosc.o
TARGET=synth

all: clean synth

$(TARGET) : $(SOURCE)
	$(CXX) -o $@ $(SOURCE) $(LDFLAGS)

.cpp.o:
	$(CXX) -c $< $(CXXFLAGS)

clean:
	rm -f $(TARGET) *.o
