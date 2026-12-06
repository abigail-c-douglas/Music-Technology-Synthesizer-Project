#include <iostream>
#include <string>
#include <thread>
#include <atomic>

#include <SDL3/SDL.h>
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_main.h>
#include <cmath>
#include <vector>

int main(int argc, char* argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        SDL_Log("SDL Init Failed: %s", SDL_GetError());
        return 1;
    }

    //window creation
    SDL_Window* window = SDL_CreateWindow("Synth Project", 640, 480, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!window || !renderer) {
        SDL_Log("Window/Renderer Creation Failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    //audio output configuration
    SDL_AudioSpec spec{};
    spec.freq = 44100;
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;

    //create audio stream
    SDL_AudioStream* stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!stream) {
        SDL_Log("Audio Stream Init Failed: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    //start audio playback
    SDL_ResumeAudioStreamDevice(stream);

    // Working variables
    bool running = true;
    bool playTone = false;
    bool keyboardPlayTone = false;
    bool runGenerator = false;
    bool altTone = false;

    float keyboardFrequency = 261.63f;

    float phase = 0.0f;
    float frequency = 0.0f;
    float sampleRate = 44100.0f;
    float amplitude = 0.0f;

    // Variables shared with the Python command reader
    std::atomic<bool> commandPlayTone(false);
    std::atomic<float> commandFrequency(261.63f);
    std::atomic<bool> commandAltTone(false);
    std::atomic<bool> commandQuit(false);

    // Read commands sent from Python
    std::thread commandThread([&]() {
        std::string command;

        while (std::getline(std::cin, command)) {

            if (command == "NOTE C") {
                commandFrequency = 261.63f;
                commandPlayTone = true;
                std::cout << "C++ RECEIVED NOTE" << std::endl;
            }
            else if (command == "NOTE D") {
                commandFrequency = 293.66f;
                commandPlayTone = true;
            }
            else if (command == "NOTE E") {
                commandFrequency = 329.63f;
                commandPlayTone = true;
            }
            else if (command == "NOTE G") {
                commandFrequency = 392.00f;
                commandPlayTone = true;
            }
            else if (command == "STOP") {
                commandPlayTone = false;
                std::cout << "C++ RECEIVED STOP" << std::endl;
            }
            else if (command == "WAVE SQUARE") {
                commandAltTone = true;
            }
            else if (command == "WAVE SINE") {
                commandAltTone = false;
            }
            else if (command == "QUIT") {
                commandQuit = true;
                break;
            }
        }
    });

    //program loop
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
                //core synthesizer triggers
                //C
                if (event.key.key == SDLK_A) {
                    keyboardFrequency = 261.63f;
                    keyboardPlayTone = true;
                //D
                } else if (event.key.key == SDLK_S) {
                    keyboardFrequency = 293.66f;
                    keyboardPlayTone = true;
                //E
                } else if (event.key.key == SDLK_D) {
                    keyboardFrequency = 329.63f;
                    keyboardPlayTone = true;
                //G
                } else if (event.key.key == SDLK_F) {
                    keyboardFrequency = 392.00f;
                    keyboardPlayTone = true;
                //change tone
                } else if (event.key.key == SDLK_Q) {
                    altTone = !altTone;
                    commandAltTone = altTone;
                }
            } else if (event.type == SDL_EVENT_KEY_UP) {
                //stop the sound if the key is released
                //this logic can probably be cleaned up
                if (event.key.key == SDLK_A || event.key.key == SDLK_S || event.key.key == SDLK_D || event.key.key == SDLK_F) {
                    keyboardPlayTone = false;
                }
            }
        }

        // combining Python and physical keyboard controls
        if (commandQuit) {
            running = false;
        }

        if (commandPlayTone) {
            playTone = true;
            frequency = commandFrequency;
        }
        else if (keyboardPlayTone) {
            playTone = true;
            frequency = keyboardFrequency;
        }
        else {
            playTone = false;
        }
        // synchronize waveform selection
        altTone = commandAltTone;
        // decay logic
        if (playTone == true && amplitude < 0.25f) {
            amplitude = 0.25f;
            runGenerator = true;
        }
        else if (playTone == false && amplitude > 0.0f) {
            amplitude -= 0.005f;

            if (amplitude <= 0.0f) {
                amplitude = 0.0f;
                runGenerator = false;
            }
        }

        //render something to the window
        if (altTone) {
            SDL_SetRenderDrawColor(renderer, 50, 160, 90, 255); //green while alt tone is active
        } else {
            SDL_SetRenderDrawColor(renderer, 30, 30, 35, 255);  //grey otherwise
        }
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);


        //core signal generators
        int minQueuedBytes = 4410 * sizeof(float);
        if (runGenerator && SDL_GetAudioStreamQueued(stream) < minQueuedBytes) {
            int numSamples = 1024;
            std::vector<float> buffer(numSamples);
            for (int i = 0; i < numSamples; ++i) {
                //sine wave generator
                if (altTone == false) {
                    buffer[i] = amplitude * std::sin(2.0f * 3.14159265f * phase);
                    phase += frequency / sampleRate;
                    if (phase >= 1.0f) {
                        phase -= 1.0f;
                    }
                }
                //square wave generator
                else {
                    buffer[i] = (phase < 0.5f) ? (amplitude) : -amplitude;
                    phase += frequency / sampleRate;
                    if (phase >= 1.0f) {
                        phase -= 1.0f;
                    }
                }
            }
            SDL_PutAudioStreamData(stream, buffer.data(), buffer.size() * sizeof(float));
        }
        SDL_Delay(5);
    }

    //clean up and exit
    if (commandThread.joinable()) {
        commandThread.detach();
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyAudioStream(stream);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
