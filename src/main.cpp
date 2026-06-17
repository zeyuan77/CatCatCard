#include "core/Game.h"

#include <exception>
#include <iostream>

int main()
{
    try
    {
        Game game;
        game.Run();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Fatal error: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
