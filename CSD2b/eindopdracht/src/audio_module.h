/*
 * audio_module.h
 *
 * Small audio output module for macOS, built on CoreAudio (AudioQueue).
 *
 * It offers the same interface as the jack_module.h that was used during the
 * lessons - the same SampleBuffer struct and the same AudioCallback base class -
 * so the synth code did not have to change. The reason for writing it is that
 * JACK is not installed on the machine this project is built on, while
 * CoreAudio is always available on macOS.
 *
 * Only output is implemented, because this project generates sound and does
 * not process any input.
 */

#pragma once

#include <AudioToolbox/AudioToolbox.h>

#include <algorithm>
#include <unistd.h>
#include <vector>

// number of frames the callback is asked to fill at once
static const int framesPerBuffer = 512;
// number of buffers that are cycled through, so playback does not stutter
static const int numQueueBuffers = 3;

/// Contains pointers to the input and output buffers, the number of channels
/// in each buffer and the number of frames.
struct SampleBuffer {
  const float **inputChannels;
  float **outputChannels;
  const int numInputChannels;
  const int numOutputChannels;
  const int numFrames;
};

/// Base class for your own audio callback. Make a subclass of this and give it
/// to an AudioModule instance.
class AudioCallback {
public:
  virtual ~AudioCallback() = default;
  /// Called once before the first process call, so effects can be prepared.
  virtual void prepare(int samplerate) {}
  /// Called every time new audio data is needed.
  virtual void process(SampleBuffer buffer) {}
};

/// Audio client. Make one instance, give it your AudioCallback subclass and
/// call init() to start playback.
class AudioModule {
public:
  explicit AudioModule(AudioCallback &audioCallback) : callback(audioCallback) {}

  ~AudioModule() { end(); }

  void init(int numInputs, int numOutputs) {
    // this module only plays back, incoming channels are ignored
    (void)numInputs;
    numOutputChannels = (numOutputs > 0) ? numOutputs : 1;

    AudioStreamBasicDescription format = {};
    format.mSampleRate = sampleRate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
    format.mFramesPerPacket = 1;
    format.mChannelsPerFrame = numOutputChannels;
    format.mBitsPerChannel = 32;
    format.mBytesPerFrame = sizeof(float) * numOutputChannels;
    format.mBytesPerPacket = format.mBytesPerFrame;

    // one buffer of samples per channel, the synth writes into these
    channelData.resize(numOutputChannels);
    channelPointers.resize(numOutputChannels);
    for (int channel = 0; channel < numOutputChannels; ++channel) {
      channelData[channel].resize(framesPerBuffer, 0.0f);
    }

    AudioQueueNewOutput(&format, queueCallback, this, nullptr, nullptr, 0, &queue);

    callback.prepare((int)sampleRate);

    for (int i = 0; i < numQueueBuffers; ++i) {
      AudioQueueBufferRef buffer;
      AudioQueueAllocateBuffer(queue, framesPerBuffer * format.mBytesPerFrame, &buffer);
      fill(buffer);
      AudioQueueEnqueueBuffer(queue, buffer, 0, nullptr);
    }

    AudioQueueStart(queue, nullptr);
  }

  int getSampleRate() const { return (int)sampleRate; }

  void end() {
    if (queue != nullptr) {
      AudioQueueStop(queue, true);
      AudioQueueDispose(queue, true);
      queue = nullptr;
    }
  }

private:
  /// CoreAudio calls this whenever a buffer has been played and can be refilled.
  static void queueCallback(void *userData, AudioQueueRef q, AudioQueueBufferRef buffer) {
    AudioModule *self = static_cast<AudioModule *>(userData);
    self->fill(buffer);
    AudioQueueEnqueueBuffer(q, buffer, 0, nullptr);
  }

  /// Let the callback write its samples and copy them into the CoreAudio buffer.
  void fill(AudioQueueBufferRef buffer) {
    for (int channel = 0; channel < numOutputChannels; ++channel) {
      std::fill(channelData[channel].begin(), channelData[channel].end(), 0.0f);
      channelPointers[channel] = channelData[channel].data();
    }

    SampleBuffer sampleBuffer{nullptr, channelPointers.data(), 0, numOutputChannels,
                              framesPerBuffer};
    callback.process(sampleBuffer);

    // CoreAudio wants the channels interleaved, the synth writes them separately
    float *output = static_cast<float *>(buffer->mAudioData);
    for (int frame = 0; frame < framesPerBuffer; ++frame) {
      for (int channel = 0; channel < numOutputChannels; ++channel) {
        output[frame * numOutputChannels + channel] = channelPointers[channel][frame];
      }
    }
    buffer->mAudioDataByteSize = framesPerBuffer * numOutputChannels * sizeof(float);
  }

  AudioCallback &callback;
  AudioQueueRef queue = nullptr;
  double sampleRate = 44100.0;
  int numOutputChannels = 1;
  std::vector<std::vector<float>> channelData;
  std::vector<float *> channelPointers;
};
