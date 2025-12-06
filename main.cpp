#include <SDL.h>
#include <fstream>
#include <iostream>
#include <random>
#include "./includes/json.hpp"
#include "./includes/argsToJson.hpp"

using json = nlohmann::json;
using namespace std;

int main(int argc, char* argv[]) {
    // Parse command-line arguments
    json params = ArgsToJson(argc, argv);
    cout << params.dump(4) << endl;

    int windowWidth = params["width"];
    int windowHeight = params["height"];
    int cellSize = params["cell_size"];
    string patternName = "glider";  // default
    if (params.contains("pattern")) patternName = params["pattern"];

    // Load JSON pattern file
    ifstream f("./includes/shapes.json");
    if (!f.is_open()) {
        cerr << "Failed to open shapes.json" << endl;
        return 1;
    }
    json shapes = json::parse(f);

    if (!shapes["shapes"].contains(patternName)) {
        cerr << "Pattern not found: " << patternName << endl;
        return 1;
    }

    json pattern = shapes["shapes"][patternName];
    int patternW = pattern["size"]["w"];
    int patternH = pattern["size"]["h"];

    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        cerr << "SDL Init Error: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Pattern Viewer",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        windowWidth, windowHeight, SDL_WINDOW_SHOWN);

    if (!window) {
        cerr << "Window Error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        cerr << "Renderer Error: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Generate a random color
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(50, 255);
    SDL_Color color = { (Uint8)dis(gen), (Uint8)dis(gen), (Uint8)dis(gen), 255 };

    // Calculate top-left offset to center pattern
    int offsetX = (windowWidth - patternW * cellSize) / 2;
    int offsetY = (windowHeight - patternH * cellSize) / 2;

    bool running = true;
    SDL_Event event;

    while (running) {
        // Event handling
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
                running = false;
        }

        // Clear screen
        SDL_SetRenderDrawColor(renderer, 30, 30, 40, 255);
        SDL_RenderClear(renderer);

        // Draw the pattern
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        for (auto& cell : pattern["cells"]) {
            int x = cell["x"];
            int y = cell["y"];
            SDL_Rect rect;
            rect.x = offsetX + (x + patternW / 2) * cellSize;
            rect.y = offsetY + (y + patternH / 2) * cellSize;
            rect.w = cellSize;
            rect.h = cellSize;
            SDL_RenderFillRect(renderer, &rect);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16); // ~60 FPS
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
