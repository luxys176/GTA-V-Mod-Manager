
#include "renderer.h"

Renderer::Renderer()
    : scene(nullptr),
      frameID(0)
{
}

bool Renderer::initialize()
{
    scene = new Scene2D(1920, 1080, 4);

    if (!scene->Init(0x1200000, 2))
    {
        delete scene;
        scene = nullptr;
        return false;
    }

    return true;
}

void Renderer::draw(int selectedItem, int currentPage)
{
    if (!scene)
        return;

    scene->FrameBufferFill({18, 19, 24});

    // Barra superior
    scene->DrawRectangle(
        0, 0, 1920, 90,
        {25, 27, 34}
    );

    // Menu lateral
    scene->DrawRectangle(
        0, 90, 340, 990,
        {22, 24, 30}
    );

    // Divisoria
    scene->DrawRectangle(
        338, 90, 2, 990,
        {45, 48, 58}
    );

    // Opcoes do menu
    for (int i = 0; i < 6; i++)
    {
        int y = 145 + i * 85;

        if (i == selectedItem)
        {
            scene->DrawRectangle(
                20, y, 300, 58,
                {30, 105, 220}
            );
        }

        scene->DrawRectangle(
            75, y + 23, 180, 10,
            i == selectedItem
                ? Color{255, 255, 255}
                : Color{105, 110, 125}
        );
    }

    // Painel principal
    scene->DrawRectangle(
        390, 135, 1480, 440,
        {30, 33, 42}
    );

    // Indicador da pagina atual
    scene->DrawRectangle(
        390, 568, 1480, 5,
        {35, 115, 235}
    );

    // Cartoes inferiores
    scene->DrawRectangle(
        390, 610, 465, 340,
        {30, 33, 42}
    );

    scene->DrawRectangle(
        880, 610, 465, 340,
        {30, 33, 42}
    );

    scene->DrawRectangle(
        1370, 610, 500, 340,
        {30, 33, 42}
    );

    // Indicador de pagina
    scene->DrawRectangle(
        420, 165 + (currentPage * 12),
        8, 35,
        {35, 115, 235}
    );

    scene->SubmitFlip(frameID);
    scene->FrameWait(frameID);
    scene->FrameBufferSwap();

    frameID++;
}

void Renderer::shutdown()
{
    if (scene)
    {
        delete scene;
        scene = nullptr;
    }
}
