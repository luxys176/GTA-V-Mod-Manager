
#ifndef UI_H
#define UI_H

#include <string>
#include <vector>

class UI {
private:
    std::vector<std::string> menuItems;
    int selectedItem;
    int currentPage;

public:
    UI();

    void initialize();

    void moveUp();
    void moveDown();

    void confirm();
    void back();

    int getSelectedItem() const;
    int getCurrentPage() const;

    std::string getSelectedName() const;
    std::string getPageName() const;
};

#endif
