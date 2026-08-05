CXX= g++
CXXFLAGS = -Wall -std=c++17
# CoreAudio is used for input and output, see audio_module.h
LDFLAGS= -framework AudioToolbox -framework CoreFoundation
SOURCE=main.o effect.o delay.o tremolo.o waveshaper.o stereochorus.o envelopefollower.o oscillator.o sine.o
TARGET=effects

all: clean effects

$(TARGET) : $(SOURCE)
	$(CXX) -o $@ $(SOURCE) $(LDFLAGS)

.cpp.o:
	$(CXX) -c $< $(CXXFLAGS)

clean:
	rm -f $(TARGET) *.o
