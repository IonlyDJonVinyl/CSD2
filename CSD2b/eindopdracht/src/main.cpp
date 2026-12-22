#include "sine.h"
#include "square.h"
#include "saw.h"
#include <iostream>
#include <fstream>
#include <mutex>
#include <thread>
#include <chrono>
#include "jack_module.h"
#include "math.h"
#include "tripleosc.h"
#include <sstream>
#include "fmosc.h"
#include "melodygenerator.h"

enum class SynthMode { both, triple, fm };

class CustomCallback : public AudioCallback {
public:
  void prepare(int rate) override {
    samplerate = (float) rate;
    osc.setSampleRate(samplerate);
    modSine.setSamplerate(samplerate);
    oscSine.setSamplerate(samplerate);
    modSine.setAmplitude(0.8); // depth of the FM
    mg.setSampleRate(samplerate);
    mg.play();
    std::cout << "\nsamplerate: " << samplerate << "\n";
  }

  void process(AudioBuffer buffer) override {
    std::unique_lock<std::mutex> lock(oscLock, std::try_to_lock);
    for (int i = 0; i < buffer.numFrames; ++i) {
      float sample = 0;
      if (lock.owns_lock()) {
        mg.tick(&osc, &fm);
        osc.tick();
        fm.tick();
        if (mode == SynthMode::triple) sample = osc.getSample();
        else if (mode == SynthMode::fm) sample = fm.getSample();
        else sample = (osc.getSample() + fm.getSample()) * 0.5f;
      }
      buffer.outputChannels[0][i] = sample;
      buffer.outputChannels[1][i] = sample;
    }
  }

  void changeOscillators(int osc1, float off1, int osc2, float off2, int osc3, float off3) {
    std::lock_guard<std::mutex> lock(oscLock);
    osc.change(osc1, off1, osc2, off2, osc3, off3);
  }

  void setSynthMode(SynthMode synthMode) {
    std::lock_guard<std::mutex> lock(oscLock);
    mode = synthMode;
  }

  MelodyGenerator* getMelodyGenerator() {
    return &mg;
  }

  private:
  std::mutex oscLock;
  SynthMode mode = SynthMode::both;
  float samplerate = 48000;
  TripleOsc osc = TripleOsc(60, 1, 0, 2, 12, 3, 0, samplerate); // 1st = MIDI, 2nd = OSC Type 1, 3th = offset Type 1 4th = OSC Type 2 5th = offset Type 2 6th = OSC Type 3, 7th = offset Type 3.

  Sine modSine = Sine(880, samplerate);
  Sine oscSine = Sine(440, samplerate);
  Fmosc fm = Fmosc(&oscSine, &modSine, 2, samplerate);

  MelodyGenerator mg = MelodyGenerator(samplerate);
};

// turns the name of a waveform into the number TripleOsc uses, 0 = unknown
int oscTypeFromName(std::string name) {
  if (name == "sine") return 1;
  if (name == "saw") return 2;
  if (name == "square") return 3;
  return 0;
}

bool writeWaveform(Oscillator &osc, const char *filename) {
  std::vector<float> buffer(static_cast<int>(std::lround(0.01 * osc.getSampleRate())));
  for (auto &sample : buffer) {
    sample = osc.getSample();
    osc.tick();
  }

  std::ofstream output(filename);
  for (float sample : buffer)
    output << sample << '\n';
  output.close();
  if (!output) {
    std::cerr << "Could not write " << filename << '\n';
    return false;
  }
  return true;
}

int main(int argc,char **argv)
{
  if (argc > 1) {
    if (argc != 2 || std::string(argv[1]) != "--export-waveforms") {
      std::cerr << "Usage: synth [--export-waveforms]\n";
      return 1;
    }
    Sine sine(440);
    Saw saw(440);
    Square square(440);
    bool sineWritten = writeWaveform(sine, "sine.txt");
    bool sawWritten = writeWaveform(saw, "saw.txt");
    bool squareWritten = writeWaveform(square, "square.txt");
    return sineWritten && sawWritten && squareWritten ? 0 : 1;
  }

  auto callback = CustomCallback {};
  auto mg = callback.getMelodyGenerator();
  mg->addNote(60, 0.25, 0.2);
  mg->addNote(64, 0.25, 0.4);
  mg->addNote(67, 0.25, 0.6);
  mg->addNote(72, 0.25, 1);
  auto jackModule = JackModule { callback };
  float master = 0.3f;
  int bpm = 120;
  mg->setAmplitude(master);

  try {
    jackModule.init(0, 2, "SynthSong");
  } catch (const std::runtime_error &e) {
    std::cerr << e.what() << "\nStart JACK2 in QjackCtl and run synth again.\n";
    return 1;
  }

  std::this_thread::sleep_for(std::chrono::seconds(1));
  mg->clear();

        std::cout<<"_______________________________________________________________"<<std::endl;
        std::cout<<"|                         PEPPY SYNTH                         |"<<std::endl;
        std::cout<<"|_____________________________________________________________|"<<std::endl;
        std::cout<<"  USER MANUAL:                                                 "<<std::endl;
        std::cout<<"  Two synths: TripleOsc (three waveforms) and FM (two sines)."<<std::endl;
        std::cout<<"  synth both / synth triple / synth fm (default: both)"<<std::endl;
        std::cout<<"  type the 'osc' command followed by the designated osc type x3"<<std::endl;
        std::cout<<"  types: sine, saw, square, offset in semitones                "<<std::endl;
        std::cout<<"  E.G: osc sine 0 sine -12 saw 8                               "<<std::endl;
        std::cout<<"                                                               "<<std::endl;
        std::cout<<"  type the midi command followed by the designated MIDI number,"<<std::endl;
        std::cout<<"  duration and amplitude                                       "<<std::endl;
        std::cout<<"  E.G: midi  72 1 0.5                                          "<<std::endl;
        std::cout<<"  E.G: midi  65 2 0.7                                          "<<std::endl;
        std::cout<<"  paste multiple lines or: midi 72 0.5 0.6 midi 60 0.5 0.6"<<std::endl;
        std::cout<<"                                                               "<<std::endl;
        std::cout<<"  or let the program make a melody: generate, root note, length"<<std::endl;
        std::cout<<"  E.G: generate 60 16                                          "<<std::endl;
        std::cout<<"                                                               "<<std::endl;
        std::cout<<"  CONTROL COMMANDS:                                            "<<std::endl;
        std::cout<<"  + = volume up                                                "<<std::endl;
        std::cout<<"  - = volume down                                              "<<std::endl;
        std::cout<<"  q = quit                                                     "<<std::endl;
        std::cout<<"  play = start melody                                          "<<std::endl;
        std::cout<<"  play tour = load and play the Tour preset                     "<<std::endl;
        std::cout<<"  bpm = show tempo / bpm 100 = set tempo (default: 120)          "<<std::endl;
        std::cout<<"  clear = clear melody                                         "<<std::endl;
        std::cout<<"  show = print the melody                                      "<<std::endl;
        std::cout<<"  reverse = play the melody backwards                          "<<std::endl;
        std::cout<<"  invert = flip the melody upside down                         "<<std::endl;

  bool running = true;
  while (running) {
      std::string line;
      if (!std::getline(std::cin, line)) break;
      for (char &character : line) {
        if (character == ';' || character == '\\') character = ' ';
      }
      std::istringstream input(line);
      std::vector<std::string> words;
      for (std::string word; input >> word;) words.push_back(word);
      if (words.empty()) continue;
      line = words[0];
      for (size_t i = 1; i < words.size(); i++) line += " " + words[i];

      // stoi/stof throw an exception on input that is not a number
      try {
        if (line == "q") {
          running = false;
          std::cout << "Stopped." << std::endl;
        } else if (line == "synth both") {
          callback.setSynthMode(SynthMode::both);
          std::cout << "TripleOsc + FM" << std::endl;
        } else if (line == "synth triple") {
          callback.setSynthMode(SynthMode::triple);
          std::cout << "TripleOsc only" << std::endl;
        } else if (line == "synth fm") {
          callback.setSynthMode(SynthMode::fm);
          std::cout << "FM only" << std::endl;
        } else if (line.rfind("osc ", 0) == 0){
          if (words.size() < 7) {
            std::cout << "need 3 oscillators, E.G: osc sine 0 sine -12 saw 8" << std::endl;
            continue;
          }
          int osc1 = oscTypeFromName(words[1]);
          int osc2 = oscTypeFromName(words[3]);
          int osc3 = oscTypeFromName(words[5]);
          if (osc1 == 0 || osc2 == 0 || osc3 == 0) {
            std::cout << "unknown oscillator type, use sine, saw or square" << std::endl;
            continue;
          }

          float off1 = std::stof(words[2]);
          float off2 = std::stof(words[4]);
          float off3 = std::stof(words[6]);
          if (!std::isfinite(off1) || !std::isfinite(off2) || !std::isfinite(off3) ||
              std::abs(off1) > 120 || std::abs(off2) > 120 || std::abs(off3) > 120) {
            std::cout << "offsets must be between -120 and 120 semitones" << std::endl;
            continue;
          }
          callback.changeOscillators(osc1, off1, osc2, off2, osc3, off3);
          std::cout << "TripleOsc: " << words[1] << " " << off1 << ", "
                    << words[3] << " " << off2 << ", " << words[5] << " " << off3 << std::endl;
        } else if (words[0] == "midi"){
          struct Note { int note; float duration; float amplitude; };
          std::vector<Note> notes;
          for (size_t i = 1; i < words.size();) {
            if (words[i] == "midi") i++;
            if (words.size() - i < 3) {
              std::cout << "E.G: midi 72 1 0.5" << std::endl;
              break;
            }
            size_t noteEnd, durationEnd, amplitudeEnd;
            int note = std::stoi(words[i], &noteEnd);
            float duration = std::stof(words[i+1], &durationEnd);
            float amplitude = std::stof(words[i+2], &amplitudeEnd);
            if (noteEnd != words[i].size() || durationEnd != words[i+1].size() ||
                amplitudeEnd != words[i+2].size() || note < 0 || note > 127 ||
                !std::isfinite(duration) || duration <= 0 ||
                !std::isfinite(amplitude) || amplitude < 0 || amplitude > 1) {
              std::cout << "use MIDI note 0-127, positive duration and amplitude 0-1" << std::endl;
              break;
            }
            notes.push_back({note, duration, amplitude});
            i += 3;
            if (i == words.size()) {
              for (const auto &n : notes) mg->addNote(n.note, n.duration, n.amplitude);
              std::cout << "Added " << notes.size() << (notes.size() == 1 ? " note." : " notes.") << std::endl;
            }
          }
          if (words.size() == 1) std::cout << "E.G: midi 72 1 0.5" << std::endl;
        } else if (line == "generate" || line.rfind("generate ", 0) == 0){
          int root = 60;
          int length = 16;
          if (words.size() > 1) root = std::stoi(words[1]);
          if (words.size() > 2) length = std::stoi(words[2]);
          if (root < 0 || root > 127 || length < 1 || length > 128) {
            std::cout << "use root 0-127 and a length of 1-128 notes" << std::endl;
            continue;
          }
          mg->generate(root, length);
          mg->play();
          std::cout << "Playing " << length << " generated notes. Type show to see them." << std::endl;
        } else if (line == "+"){
          master = std::min(1.0f, master + 0.1f);
          mg->setAmplitude(master);
          std::cout << "Volume: " << master << std::endl;
        } else if (line == "-"){
          master = master - 0.1;
          if (master < 0) master = 0;
          mg->setAmplitude(master);
          std::cout << "Volume: " << master << std::endl;
        } else if (words[0] == "bpm"){
          if (words.size() == 2) {
            size_t end;
            int newBpm = std::stoi(words[1], &end);
            if (end != words[1].size() || newBpm < 30 || newBpm > 300) {
              std::cout << "use bpm 30-300" << std::endl;
              continue;
            }
            bpm = newBpm;
            mg->setBpm(bpm);
          } else if (words.size() != 1) {
            std::cout << "E.G: bpm 100" << std::endl;
            continue;
          }
          std::cout << "Tempo: " << bpm << " BPM" << std::endl;
        } else if (line == "play tour"){
          mg->playTour();
          std::cout << "Playing Tour." << std::endl;
        } else if (line == "play"){
          std::cout << (mg->play() ? "Playing melody." : "No notes. Use midi or generate.") << std::endl;
        } else if (line == "clear"){
          mg->clear();
          std::cout << "Melody cleared." << std::endl;
        } else if (line == "show"){
          mg->print();
        } else if (line == "reverse"){
          mg->reverse();
          std::cout << (mg->play() ? "Playing reversed melody." : "No notes. Use midi or generate.") << std::endl;
        } else if (line == "invert"){
          mg->invert();
          std::cout << (mg->play() ? "Playing inverted melody." : "No notes. Use midi or generate.") << std::endl;
        } else if (line != "") {
          std::cout << "unknown command" << std::endl;
        }
      } catch (const std::exception &e) {
        std::cout << "that is not a number" << std::endl;
      }
  }

  //end the program
  return 0;
} // main()
