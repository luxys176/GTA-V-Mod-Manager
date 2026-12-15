
#include "renderer.h"

static const Color WHITE = {240, 242, 248};
static const Color MUTED = {135, 143, 158};
static const Color BLUE = {35, 115, 240};
static const Color GREEN = {70, 200, 130};

static const char* menuNames[6] =
{
    "INICIO",
    "GTA V",
    "MODS",
    "INSTALAR MODS",
    "CONFIGURACOES",
    "SOBRE"
};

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

    if (selectedItem < 0 || selectedItem > 5)
        selectedItem = 0;

    if (currentPage < 0 || currentPage > 5)
        currentPage = 0;

    scene->FrameBufferFill({18, 19, 24});

    // CABECALHO
    scene->DrawRectangle(
        0, 0, 1920, 90,
        {25, 27, 34}
    );

    scene->DrawText(
        40, 27,
        "GTA V MOD MANAGER",
        6,
        WHITE
    );

    scene->DrawText(
        1570, 35,
        "GOLDHEN",
        4,
        GREEN
    );

    // MENU LATERAL
    scene->DrawRectangle(
        0, 90, 340, 990,
        {22, 24, 30}
    );

    scene->DrawRectangle(
        338, 90, 2, 990,
        {45, 48, 58}
    );

    scene->DrawText(
        35, 115,
        "MENU PRINCIPAL",
        3,
        MUTED
    );

    for (int i = 0; i < 6; i++)
    {
        int y = 165 + i * 90;

        if (i == selectedItem)
        {
            scene->DrawRectangle(
                18, y - 12, 304, 64,
                {30, 90, 180}
            );

            scene->DrawRectangle(
                18, y - 12, 5, 64,
                BLUE
            );
        }

        scene->DrawText(
            40, y + 8,
            menuNames[i],
            4,
            i == selectedItem ? WHITE : MUTED
        );
    }

    // PAINEL PRINCIPAL
    scene->DrawRectangle(
        390, 135, 1480, 440,
        {30, 33, 42}
    );

    scene->DrawRectangle(
        390, 135, 8, 440,
        BLUE
    );

    scene->DrawText(
        440, 185,
        menuNames[currentPage],
        8,
        WHITE
    );

    scene->DrawText(
        440, 280,
        "GERENCIADOR DE MODS PARA GTA V",
        4,
        MUTED
    );

    scene->DrawText(
        440, 350,
        "CONTROLE SEUS MODS DIRETAMENTE NO PS4",
        4,
        WHITE
    );

    scene->DrawText(
        440, 430,
        "NAVEGUE COM O CONTROLE DUALSHOCK 4",
        3,
        MUTED
    );

    // INDICADOR INFERIOR
    scene->DrawRectangle(
        390, 568, 1480, 5,
        BLUE
    );

    // CARTAO 1
    scene->DrawRectangle(
        390, 610, 465, 340,
        {30, 33, 42}
    );

    scene->DrawText(
        430, 655,
        "JOGO",
        5,
        MUTED
    );

    scene->DrawText(
        430, 725,
        "GTA V",
        8,
        WHITE
    );

    scene->DrawText(
        430, 810,
        "PLAYSTATION 4",
        4,
        MUTED
    );

    // CARTAO 2
    scene->DrawRectangle(
        880, 610, 465, 340,
        {30, 33, 42}
    );

    scene->DrawText(
        920, 655,
        "MODS",
        5,
        MUTED
    );

    scene->DrawText(
        920, 725,
        "VELORA",
        8,
        WHITE
    );

    scene->DrawText(
        920, 810,
        "GERENCIAMENTO",
        4,
        MUTED
    );

    // CARTAO 3
    scene->DrawRectangle(
        1370, 610, 500, 340,
        {30, 33, 42}
    );

    scene->DrawText(
        1410, 655,
        "SISTEMA",
        5,
        MUTED
    );

    scene->DrawText(
        1410, 725,
        "GOLDHEN",
        7,
        GREEN
    );

    scene->DrawText(
        1410, 810,
        "PS4 DESBLOQUEADO",
        4,
        MUTED
    );

    // RODAPE
    scene->DrawText(
        390, 1000,
        "X - SELECIONAR",
        3,
        MUTED
    );

    scene->DrawText(
        700, 1000,
        "O - VOLTAR",
        3,
        MUTED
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
