#include "app.hpp"

#include <SDL3/SDL_main.h>

int main(int argc, char* argv[])
{
    pple::viewer::App app;
    return app.run(argc, argv);
}