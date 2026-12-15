
#include <iostream>
#include "config.h"

int main() {
    Config config;
    int option = 0;

    std::cout << "============================\n";
    std::cout << "     GTA V MOD MANAGER\n";
    std::cout << "============================\n\n";

    std::cout << "Selecione a regiao do GTA V:\n";
    std::cout << "1 - USA (CUSA00419)\n";
    std::cout << "2 - EUR (CUSA00411)\n";
    std::cout << "\nOpcao: ";

    std::cin >> option;

    if (option == 1) {
        config.setRegion(GameRegion::USA);
    } else if (option == 2) {
        config.setRegion(GameRegion::EUR);
    } else {
        std::cout << "Opcao invalida!\n";
        return 1;
    }

    std::cout << "\nRegiao selecionada: "
              << config.getRegionName() << "\n";

    std::cout << "Title ID: "
              << config.getTitleID() << "\n";

    std::cout << "\nProjeto iniciado!\n";

    return 0;
}
