#include "station_tree.hpp"

#include <iostream>

namespace {

void print_selection(const char* title, const Selection& selection) {
    std::cout << title << " (" << selection.size() << "):\n";
    for (std::size_t i = 0; i < selection.size(); ++i) {
        const auto station = selection[i].lock();
        if (station) {
            std::cout << station->name() << ' ' << station->line() << ' '
                      << station->flow() << '\n';
        } else {
            std::cout << "<expired>\n";
        }
    }
}

}  // namespace

int main() {
    StationTree tree;
    tree.insert(Station("Комсомольская", "Кольцевая", 120000));
    tree.insert(Station("Парк культуры", "Сокольническая", 85000));
    tree.insert(Station("Киевская", "Арбатско-Покровская", 110000));
    tree.insert(Station("Чистые пруды", "Сокольническая", 65000));
    tree.insert(Station("Курская", "Кольцевая", 95000));
    tree.insert(Station("Лубянка", "Сокольническая", 70000));

    const AllStationsSelector all;
    print_selection("Симметричный обход", tree.select(all));

    const LineSelector selector("Сокольническая");
    Selection selected = tree.select(selector);
    print_selection("Выборка по линии Сокольническая", selected);

    tree.remove(Station("", "", 65000));
    print_selection("После удаления станции с потоком 65000", selected);

    return 0;
}
