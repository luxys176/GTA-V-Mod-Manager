
#include "renderer.h"

static const Color WHITE = {240, 242, 248};
static const Color MUTED = {135, 143, 158};
static const Color BLUE = {35, 115, 240};
static const Color GREEN = {70, 200, 130};
static const Color RED = {220, 85, 85};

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

void Renderer::draw(
    int selectedItem,
    int currentPage,
    const Config& config,
    bool saveStatus,
    const std::string& operationStatus
)
{
    if (!scene)
        return;

    if (selectedItem < 0 || selectedItem > 5)
        selectedItem = 0;

    if (currentPage < 0 || currentPage > 5)
        currentPage = 0;

    scene->FrameBufferFill({18, 19, 24});

    // CABECALHO
    scene->DrawRectangle(0, 0, 1920, 90, {25, 27, 34});
    scene->DrawText(40, 27, "GTA V MOD MANAGER", 6, WHITE);
    scene->DrawText(1570, 35, "GOLDHEN", 4, GREEN);

    // MENU LATERAL
    scene->DrawRectangle(0, 90, 340, 990, {22, 24, 30});
    scene->DrawRectangle(338, 90, 2, 990, {45, 48, 58});
    scene->DrawText(35, 115, "MENU PRINCIPAL", 3, MUTED);

    for (int i = 0; i < 6; i++)
    {
        int y = 165 + i * 90;

        if (i == selectedItem)
        {
            scene->DrawRectangle(
                18, y - 12, 304, 64, {30, 90, 180}
            );

            scene->DrawRectangle(
                18, y - 12, 5, 64, BLUE
            );
        }

        scene->DrawText(
            40,
            y + 8,
            menuNames[i],
            4,
            i == selectedItem ? WHITE : MUTED
        );
    }

    // PAINEL PRINCIPAL
    scene->DrawRectangle(390, 135, 1480, 815, {30, 33, 42});
    scene->DrawRectangle(390, 135, 8, 815, BLUE);

    switch (currentPage)
    {
        case 0:
            scene->DrawText(440, 185, "BEM VINDO", 8, WHITE);
            scene->DrawText(440, 290, "GERENCIADOR DE MODS PARA GTA V", 4, MUTED);
            scene->DrawText(440, 370, "CONTROLE SEUS MODS DIRETAMENTE NO PS4", 4, WHITE);

            scene->DrawText(440, 500, "JOGO", 4, MUTED);
            scene->DrawText(440, 560, "GRAND THEFT AUTO V", 6, WHITE);

            scene->DrawText(440, 680, "MOD DISPONIVEL", 4, MUTED);
            scene->DrawText(440, 740, "VELORA", 6, GREEN);
            break;

        case 1:
            scene->DrawText(440, 185, "GTA V", 8, WHITE);
            scene->DrawText(440, 300, "INFORMACOES DO JOGO", 4, MUTED);
            scene->DrawText(440, 390, "PLATAFORMA: PLAYSTATION 4", 4, WHITE);
            scene->DrawText(440, 480, "REGIAO:", 4, MUTED);
            scene->DrawText(700, 480, config.getRegionName().c_str(), 4, WHITE);
            scene->DrawText(440, 560, "TITLE ID:", 4, MUTED);
            scene->DrawText(
                700, 560,
                config.getTitleID().empty()
                    ? "NAO DEFINIDO"
                    : config.getTitleID().c_str(),
                4,
                config.getTitleID().empty() ? RED : GREEN
            );
            break;

        case 2:
            scene->DrawText(440, 185, "GERENCIAR MODS", 7, WHITE);
            scene->DrawText(440, 300, "MOD DISPONIVEL", 4, MUTED);
            scene->DrawText(440, 390, "VELORA", 7, GREEN);
            scene->DrawText(440, 500, "X - DESINSTALAR VELORA", 4, WHITE);
            scene->DrawText(440, 610, operationStatus.empty() ? "STATUS: NAO VERIFICADO" : operationStatus.c_str(), 3, operationStatus.empty() ? RED : GREEN);
            break;

        case 3:
            scene->DrawText(440, 185, "INSTALAR MODS", 7, WHITE);
            scene->DrawText(440, 300, "MOD DISPONIVEL", 4, MUTED);
            scene->DrawText(440, 390, "VELORA", 7, GREEN);
            scene->DrawText(440, 500, "X - INSTALAR VELORA", 4, WHITE);
            scene->DrawText(440, 610, operationStatus.empty() ? "PRONTO PARA INSTALAR" : operationStatus.c_str(), 3, operationStatus.empty() ? MUTED : GREEN);
            break;

        case 4:
            scene->DrawText(440, 185, "CONFIGURACOES", 7, WHITE);
            scene->DrawText(440, 300, "REGIAO DO GTA V", 4, MUTED);

            scene->DrawText(
                440, 390,
                config.region == GameRegion::USA
                    ? "> CUSA00419 - USA"
                    : "CUSA00419 - USA",
                4,
                config.region == GameRegion::USA ? GREEN : WHITE
            );

            scene->DrawText(
                440, 470,
                config.region == GameRegion::EUR
                    ? "> CUSA00411 - EUR"
                    : "CUSA00411 - EUR",
                4,
                config.region == GameRegion::EUR ? GREEN : WHITE
            );

            scene->DrawText(440, 590, "ESQUERDA: USA", 3, MUTED);
            scene->DrawText(440, 640, "DIREITA: EUR", 3, MUTED);

            scene->DrawText(
                440, 730,
                config.region == GameRegion::UNKNOWN
                    ? "ESCOLHA UMA REGIAO"
                    : (saveStatus
                        ? "CONFIGURACAO SALVA"
                        : "ERRO AO SALVAR CONFIGURACAO"),
                3,
                config.region == GameRegion::UNKNOWN
                    ? MUTED
                    : (saveStatus ? GREEN : RED)
            );
            break;

        case 5:
            scene->DrawText(440, 185, "SOBRE", 8, WHITE);
            scene->DrawText(440, 300, "GTA V MOD MANAGER", 5, WHITE);
            scene->DrawText(440, 390, "VERSAO 1.00", 4, MUTED);
            scene->DrawText(440, 480, "DESENVOLVIDO PARA PS4", 4, MUTED);
            scene->DrawText(440, 570, "REQUER GOLDHEN", 4, GREEN);
            break;
    }

    // RODAPE
    scene->DrawRectangle(390, 970, 1480, 3, {45, 48, 58});
    scene->DrawText(390, 1000, "X - SELECIONAR", 3, MUTED);
    scene->DrawText(700, 1000, "O - VOLTAR", 3, MUTED);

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
