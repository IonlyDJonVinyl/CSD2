/*
 * audio_module.h
 *
 * Audio input and output for macOS, built on CoreAudio (AudioQueue).
 *
 * It offers the same interface as the jack_module.h used during the lessons -
 * the same buffer struct and the same AudioCallback base class - so the effect
 * code does not depend on which audio system is underneath. It was written
 * because JACK is not installed on the machine this project is built on, while
 * CoreAudio is always available on macOS.
 *
 * Input and output each have their own queue. The input queue writes its
 * samples into a ring buffer and the output queue reads them out again, which
 * lets the two run at their own pace. If the input has not delivered anything
 * yet, silence is read, so the program never blocks or crashes.
 */

#pragma once

#include <AudioToolbox/AudioToolbox.h>

#include <atomic>
#include <unistd.h>
#include <vector>

// number of frames the effects get to process at once
static const int framesPerBuffer = 512;
// number of buffers each queue cycles through
static const int numQueueBuffers = 3;
// size of the ring buffer between input and output, in frames
static const int ringFrames = 8192;

/// Pointers to the input and output samples, plus the number of channels and frames.
struct SampleBuffer {
  const float **inputChannels;
  float **outputChannels;
  const int numInputChannels;
  const int numOutputChannels;
  const int numFrames;
};

/// Base class for your own audio callback. Make a subclass and give it to an AudioModule.
class AudioCallback {
public:
  virtual ~AudioCallback() = default;
  virtual void prepare(int samplerate) {}
  virtual void process(SampleBuffer buffer) {}
};

class AudioModule {
public:
  explicit AudioModule(AudioCallback &audioCallback) : callback(audioCallback) {}

  ~AudioModule() { end(); }

  void init(int numInputs, int numOutputs) {
    numInputChannels = (numInputs > 0) ? numInputs : 1;
    numOutputChannels = (numOutputs > 0) ? numOutputs : 1;

    ring.assign((size_t)ringFrames * numInputChannels, 0.0f);

    inputData.resize(numInputChannels);
    inputPointers.resize(numInputChannels);
    outputData.resize(numOutputChannels);
    outputPointers.resize(numOutputChannels);
    for (int c = 0; c < numInputChannels; ++c) inputData[c].resize(framesPerBuffer, 0.0f);
    for (int c = 0; c < numOutputChannels; ++c) outputData[c].resize(framesPerBuffer, 0.0f);

    startInput();
    callback.prepare((int)sampleRate);
    startOutput();
  }

  int getSampleRate() const { return (int)sampleRate; }

  void end() {
    if (outputQueue != nullptr) {
      AudioQueueStop(outputQueue, true);
      AudioQueueDispose(outputQueue, true);
      outputQueue = nullptr;
    }
    if (inputQueue != nullptr) {
      AudioQueueStop(inputQueue, true);
      AudioQueueDispose(inputQueue, true);
      inputQueue = nullptr;
    }
  }

private:
  AudioStreamBasicDescription makeFormat(int channels) {
    AudioStreamBasicDescription format = {};
    format.mSampleRate = sampleRate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
    format.mFramesPerPacket = 1;
    format.mChannelsPerFrame = channels;
    format.mBitsPerChannel = 32;
    format.mBytesPerFrame = sizeof(float) * channels;
    format.mBytesPerPacket = format.mBytesPerFrame;
    return format;
  }

  void startInput() {
    AudioStreamBasicDescription format = makeFormat(numInputChannels);
    AudioQueueNewInput(&format, inputCallback, this, nullptr, nullptr, 0, &inputQueue);
    for (int i = 0; i < numQueueBuffers; ++i) {
      AudioQueueBufferRef buffer;
      AudioQueueAllocateBuffer(inputQueue, framesPerBuffer * format.mBytesPerFrame, &buffer);
      AudioQueueEnqueueBuffer(inputQueue, buffer, 0, nullptr);
    }
    AudioQueueStart(inputQueue, nullptr);
  }

  void startOutput() {
    AudioStreamBasicDescription format = makeFormat(numOutputChannels);
    AudioQueueNewOutput(&format, outputCallback, this, nullptr, nullptr, 0, &outputQueue);
    for (int i = 0; i < numQueueBuffers; ++i) {
      AudioQueueBufferRef buffer;
      AudioQueueAllocateBuffer(outputQueue, framesPerBuffer * format.mBytesPerFrame, &buffer);
      fill(buffer);
      AudioQueueEnqueueBuffer(outputQueue, buffer, 0, nullptr);
    }
    AudioQueueStart(outputQueue, nullptr);
  }

  /// Called when the input has new samples: store them in the ring buffer.
  static void inputCallback(void *userData, AudioQueueRef q, AudioQueueBufferRef buffer,
                            const AudioTimeStamp *, UInt32, const AudioStreamPacketDescription *) {
    AudioModule *self = static_cast<AudioModule *>(userData);
    const float *samples = static_cast<const float *>(buffer->mAudioData);
    int numValues = buffer->mAudioDataByteSize / sizeof(float);

    int position = self->writePosition.load();
    for (int i = 0; i < numValues; ++i) {
      self->ring[position] = samples[i];
      position++;
      if (position >= (int)self->ring.size()) position = 0;
    }
    self->writePosition.store(position);

    AudioQueueEnqueueBuffer(q, buffer, 0, nullptr);
  }

  /// Called when the output needs new samples.
  static void outputCallback(void *userData, AudioQueueRef q, AudioQueueBufferRef buffer) {
    AudioModule *self = static_cast<AudioModule *>(userData);
    self->fill(buffer);
    AudioQueueEnqueueBuffer(q, buffer, 0, nullptr);
  }

  /// Read the input from the ring buffer, let the callback process it and write the result out.
  void fill(AudioQueueBufferRef buffer) {
    int write = writePosition.load();
    int read = readPosition;

    for (int frame = 0; frame < framesPerBuffer; ++frame) {
      for (int channel = 0; channel < numInputChannels; ++channel) {
        if (read != write) {
          inputData[channel][frame] = ring[read];
          read++;
          if (read >= (int)ring.size()) read = 0;
        } else {
          // input has nothing ready, use silence instead of waiting
          inputData[channel][frame] = 0.0f;
        }
      }
    }
    readPosition = read;

    for (int c = 0; c < numInputChannels; ++c) inputPointers[c] = inputData[c].data();
    for (int c = 0; c < numOutputChannels; ++c) {
      std::fill(outputData[c].begin(), outputData[c].end(), 0.0f);
      outputPointers[c] = outputData[c].data();
    }

    SampleBuffer sampleBuffer{const_cast<const float **>(inputPointers.data()),
                              outputPointers.data(), numInputChannels,
                              numOutputChannels, framesPerBuffer};
    callback.process(sampleBuffer);

    // CoreAudio wants the channels interleaved
    float *output = static_cast<float *>(buffer->mAudioData);
    for (int frame = 0; frame < framesPerBuffer; ++frame) {
      for (int channel = 0; channel < numOutputChannels; ++channel) {
        output[frame * numOutputChannels + channel] = outputPointers[channel][frame];
      }
    }
    buffer->mAudioDataByteSize = framesPerBuffer * numOutputChannels * sizeof(float);
  }

  AudioCallback &callback;
  AudioQueueRef inputQueue = nullptr;
  AudioQueueRef outputQueue = nullptr;
  double sampleRate = 44100.0;
  int numInputChannels = 1;
  int numOutputChannels = 1;

  std::vector<float> ring;
  std::atomic<int> writePosition{0};
  int readPosition = 0;

  std::vector<std::vector<float>> inputData;
  std::vector<std::vector<float>> outputData;
  std::vector<float *> inputPointers;
  std::vector<float *> outputPointers;
};
