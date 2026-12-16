#include "renderer.h"

static const Color WHITE = {240, 242, 248};
static const Color MUTED = {135, 143, 158};
static const Color BLUE = {35, 115, 240};
static const Color GREEN = {70, 200, 130};
static const Color RED = {220, 85, 85};
static const Color PANEL = {30, 33, 42};
static const Color TILE = {39, 43, 54};

static const char* menuNames[6] =
{
    "INICIO",
    "GTA V",
    "BIBLIOTECA",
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

    if (!scene->Init(0x1400000, 2))
    {
        delete scene;
        scene = nullptr;
        return false;
    }

    return true;
}

void Renderer::showFatalError(const char* message)
{
    if (!scene)
        return;

    scene->FrameBufferFill({17, 19, 25});
    scene->DrawRectangle(0, 0, 1920, 12, {220, 85, 85});
    scene->DrawText(80, 120, "GTA V MOD MANAGER", 7, WHITE);
    scene->DrawText(80, 270, "STARTUP ERROR", 8, RED);
    scene->DrawText(80, 390, message ? message : "UNKNOWN ERROR", 4, WHITE);
    scene->DrawText(80, 510, "CHECK /DATA/GTAVMODMANAGER/GTMM.LOG", 3, MUTED);
    scene->SubmitFlip(frameID);
    scene->FrameWait(frameID);
    scene->FrameBufferSwap();
    frameID++;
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

    scene->FrameBufferFill({17, 19, 25});

    // BARRA SUPERIOR
    scene->DrawRectangle(0, 0, 1920, 92, {24, 27, 35});
    scene->DrawRectangle(0, 89, 1920, 3, {43, 48, 60});
    scene->DrawText(42, 25, "GTA V MOD MANAGER", 6, WHITE);
    scene->DrawText(42, 62, "GERENCIADOR DE MODIFICACOES", 2, MUTED);
    scene->DrawText(1635, 35, "GOLDHEN", 4, GREEN);

    // MENU LATERAL
    scene->DrawRectangle(0, 92, 340, 988, {22, 24, 31});
    scene->DrawRectangle(338, 92, 2, 988, {43, 48, 60});
    scene->DrawText(34, 125, "MENU", 3, MUTED);

    for (int i = 0; i < 6; i++)
    {
        int y = 178 + i * 88;

        if (i == selectedItem)
        {
            scene->DrawRectangle(16, y - 13, 306, 62, {31, 75, 139});
            scene->DrawRectangle(16, y - 13, 5, 62, BLUE);
        }

        scene->DrawText(
            39, y + 7, menuNames[i], 3,
            i == selectedItem ? WHITE : MUTED
        );
    }

    // AREA PRINCIPAL
    scene->DrawRectangle(378, 125, 1500, 825, PANEL);

    switch (currentPage)
    {
        case 0:
            scene->DrawText(430, 170, "BEM-VINDO", 7, WHITE);
            scene->DrawText(430, 245, "Sua biblioteca de modificacoes para GTA V.", 3, MUTED);

            scene->DrawText(430, 350, "MOD DISPONIVEL", 3, MUTED);
            scene->DrawRectangle(430, 395, 390, 390, TILE);
            scene->DrawRectangle(430, 395, 390, 8, GREEN);
            scene->DrawText(470, 465, "VELORA", 7, GREEN);
            scene->DrawText(470, 535, "MOD MENU", 3, WHITE);
            scene->DrawText(470, 650, "1 MOD NA BIBLIOTECA", 2, MUTED);

            scene->DrawText(900, 410, "ATALHO", 3, MUTED);
            scene->DrawText(900, 475, "Abra BIBLIOTECA para gerenciar", 3, WHITE);
            scene->DrawText(900, 525, "ou INSTALAR MODS para instalar.", 3, WHITE);
            break;

        case 1:
            scene->DrawText(430, 170, "GRAND THEFT AUTO V", 7, WHITE);
            scene->DrawText(430, 270, "INFORMACOES DO JOGO", 3, MUTED);
            scene->DrawText(430, 350, "PLATAFORMA: PLAYSTATION 4", 4, WHITE);
            scene->DrawText(430, 445, "REGIAO:", 3, MUTED);
            scene->DrawText(700, 445, config.getRegionName().c_str(), 4, WHITE);
            scene->DrawText(430, 525, "TITLE ID:", 3, MUTED);
            scene->DrawText(
                700, 525,
                config.getTitleID().empty() ? "NAO DEFINIDO" : config.getTitleID().c_str(),
                4,
                config.getTitleID().empty() ? RED : GREEN
            );
            scene->DrawText(430, 680, "A regiao selecionada define onde o plugin sera registrado.", 3, MUTED);
            break;

        case 2:
            // BIBLIOTECA EM GRADE, COM OS MODS COMO ITENS CENTRAIS
            scene->DrawText(425, 158, "BIBLIOTECA DE MODS", 6, WHITE);
            scene->DrawText(425, 210, "Selecione um mod para ver as opcoes disponiveis.", 3, MUTED);

            // Cartao do mod
            scene->DrawRectangle(430, 285, 390, 500, {20, 23, 30});
            scene->DrawRectangle(430, 285, 390, 9, GREEN);
            scene->DrawRectangle(452, 310, 346, 270, {49, 58, 74});
            scene->DrawRectangle(452, 310, 346, 4, BLUE);
            scene->DrawText(490, 385, "VELORA", 8, WHITE);
            scene->DrawText(490, 455, "GTA V", 4, GREEN);
            scene->DrawText(490, 525, "MOD MENU", 3, MUTED);
            scene->DrawText(470, 625, "VELORA", 5, WHITE);
            scene->DrawText(470, 685, "Pacote disponivel", 3, GREEN);
            scene->DrawText(470, 740, "X - DESINSTALAR", 3, WHITE);

            // Painel de detalhes
            scene->DrawRectangle(870, 285, 900, 500, TILE);
            scene->DrawText(920, 335, "DETALHES DO MOD", 3, MUTED);
            scene->DrawText(920, 405, "VELORA", 6, WHITE);
            scene->DrawText(920, 475, "Modificacao para GTA V no PS4.", 3, MUTED);
            scene->DrawText(920, 555, "ARQUIVOS", 3, MUTED);
            scene->DrawText(920, 605, "Plugin SPRX + arquivos de dados", 3, WHITE);
            scene->DrawText(920, 685, "OPERACAO", 3, MUTED);
            scene->DrawText(
                920, 735,
                operationStatus.empty() ? "Aguardando comando" : operationStatus.c_str(),
                3,
                operationStatus.empty() ? WHITE : GREEN
            );
            break;

        case 3:
            scene->DrawText(425, 158, "INSTALAR MODS", 6, WHITE);
            scene->DrawText(425, 210, "Escolha um pacote da lista para instalar.", 3, MUTED);

            scene->DrawRectangle(430, 285, 390, 500, {20, 23, 30});
            scene->DrawRectangle(430, 285, 390, 9, BLUE);
            scene->DrawRectangle(452, 310, 346, 270, {49, 58, 74});
            scene->DrawRectangle(452, 310, 346, 4, BLUE);
            scene->DrawText(490, 385, "VELORA", 8, WHITE);
            scene->DrawText(490, 455, "GTA V", 4, GREEN);
            scene->DrawText(490, 525, "MOD MENU", 3, MUTED);
            scene->DrawText(470, 625, "VELORA", 5, WHITE);
            scene->DrawText(470, 685, "Pronto para instalar", 3, GREEN);
            scene->DrawText(470, 740, "X - INSTALAR", 3, WHITE);

            scene->DrawRectangle(870, 285, 900, 500, TILE);
            scene->DrawText(920, 335, "INSTALACAO", 3, MUTED);
            scene->DrawText(920, 405, "VELORA", 6, WHITE);
            scene->DrawText(920, 475, "Os arquivos do mod ja estao incluidos", 3, WHITE);
            scene->DrawText(920, 520, "no aplicativo. Nao precisa manter o USB", 3, WHITE);
            scene->DrawText(920, 565, "conectado durante a instalacao.", 3, WHITE);
            scene->DrawText(920, 665, "STATUS", 3, MUTED);
            scene->DrawText(
                920, 725,
                operationStatus.empty() ? "Aguardando comando" : operationStatus.c_str(),
                3,
                operationStatus.empty() ? WHITE : GREEN
            );
            break;

        case 4:
            scene->DrawText(430, 170, "CONFIGURACOES", 7, WHITE);
            scene->DrawText(430, 270, "REGIAO DO GTA V", 3, MUTED);

            scene->DrawRectangle(
                430, 335, 560, 76,
                config.region == GameRegion::USA ? BLUE : TILE
            );
            scene->DrawText(
                465, 360, "CUSA00419 - USA", 4,
                config.region == GameRegion::USA ? GREEN : WHITE
            );

            scene->DrawRectangle(
                430, 435, 560, 76,
                config.region == GameRegion::EUR ? BLUE : TILE
            );
            scene->DrawText(
                465, 460, "CUSA00411 - EUR", 4,
                config.region == GameRegion::EUR ? GREEN : WHITE
            );

            scene->DrawText(430, 590, "ESQUERDA: USA", 3, MUTED);
            scene->DrawText(430, 640, "DIREITA: EUR", 3, MUTED);
            scene->DrawText(
                430, 730,
                config.region == GameRegion::UNKNOWN
                    ? "ESCOLHA UMA REGIAO"
                    : (saveStatus ? "CONFIGURACAO SALVA" : "ERRO AO SALVAR CONFIGURACAO"),
                3,
                config.region == GameRegion::UNKNOWN ? MUTED : (saveStatus ? GREEN : RED)
            );
            break;

        case 5:
            scene->DrawText(430, 170, "SOBRE", 7, WHITE);
            scene->DrawText(430, 300, "GTA V MOD MANAGER", 5, WHITE);
            scene->DrawText(430, 390, "VERSAO 1.00", 3, MUTED);
            scene->DrawText(430, 480, "DESENVOLVIDO PARA PLAYSTATION 4", 3, MUTED);
            scene->DrawText(430, 570, "REQUER GOLDHEN", 3, GREEN);
            break;
    }

    // RODAPE / CONTROLES
    scene->DrawRectangle(378, 970, 1500, 3, {43, 48, 60});
    scene->DrawText(400, 1000, "X - SELECIONAR", 3, MUTED);
    scene->DrawText(690, 1000, "O - VOLTAR", 3, MUTED);
    scene->DrawText(1510, 1000, "GTA V MOD MANAGER", 2, MUTED);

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
