
#include "renderer.h"

int main()
{
    Renderer renderer;

    if (!renderer.initialize())
        return 1;

    while (true)
    {
        renderer.draw();
    }

    renderer.shutdown();

    return 0;
}
