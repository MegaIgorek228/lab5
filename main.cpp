#include "station_tree.hpp"

#include <iostream>
#include <memory>

namespace {

void print_selection(const char* title, const Selection& selection) {
    std::cout << title << " (" << selection.size() << "):\n";
    for (std::size_t i = 0; i < selection.size(); ++i) {
        const std::shared_ptr<Station> station = selection.lock(i);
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
    static_cast<void>(tree.insert(Station("Комсомольская", "Кольцевая", 120000)));
    static_cast<void>(tree.insert(Station("Парк культуры", "Сокольническая", 85000)));
    static_cast<void>(tree.insert(Station("Киевская", "Арбатско-Покровская", 110000)));
    static_cast<void>(tree.insert(Station("Чистые пруды", "Сокольническая", 65000)));
    static_cast<void>(tree.insert(Station("Курская", "Кольцевая", 95000)));
    static_cast<void>(tree.insert(Station("Лубянка", "Сокольническая", 70000)));

    const AllStationsSelector all;
    print_selection("Симметричный обход", tree.select(all));

    const LineSelector selector("Сокольническая");
    Selection selected = tree.select(selector);
    print_selection("Выборка по линии Сокольническая", selected);

    static_cast<void>(tree.remove(Station("", "", 65000)));
    print_selection("После удаления станции с потоком 65000", selected);

    return 0;
}
