
#include "ui.h"

UI::UI()
    : selectedItem(0),
      currentPage(0) {

    menuItems = {
        "Inicio",
        "GTA V",
        "Mods",
        "Instalar Mods",
        "Configuracoes",
        "Sobre"
    };
}

void UI::initialize() {
    selectedItem = 0;
    currentPage = 0;
}

void UI::moveUp() {
    if (selectedItem > 0) {
        selectedItem--;
    } else {
        selectedItem = menuItems.size() - 1;
    }
}

void UI::moveDown() {
    if (selectedItem < static_cast<int>(menuItems.size()) - 1) {
        selectedItem++;
    } else {
        selectedItem = 0;
    }
}

void UI::confirm() {
    currentPage = selectedItem;
}

void UI::back() {
    currentPage = 0;
}

int UI::getSelectedItem() const {
    return selectedItem;
}

int UI::getCurrentPage() const {
    return currentPage;
}

std::string UI::getSelectedName() const {
    return menuItems[selectedItem];
}

std::string UI::getPageName() const {
    if (currentPage >= 0 &&
        currentPage < static_cast<int>(menuItems.size())) {
        return menuItems[currentPage];
    }

    return "Inicio";
}
