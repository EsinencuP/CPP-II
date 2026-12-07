#include <iostream>
#include <array>
#include <optional>
#include <string_view>
#include <cassert>
#include <cstddef>

struct Book {
    std::string_view title; // у книги есть название 
};

struct Bookshelf {
    std::array<std::optional<Book>, 5> slots{}; // 5 слотов у шкафа
};

bool shelve_book(Bookshelf* shelf, std::size_t index, Book book) { 
    assert(shelf != nullptr); // существует ли полка
    assert(index < shelf->slots.size()); // существует ли индекс 

    if (shelf->slots[index].has_value()) { // если выбранный индекс занят
        return false; // не можем положить
    }

    shelf->slots[index] = book; // если не выкинуло до этого момента, то ставим книгу

    return true; // возвращаем тру
}

bool take_book(Bookshelf& shelf, std::size_t index) {
    assert(index < shelf.slots.size()); // проверяем если есть индекс

    if (!shelf.slots[index].has_value()) { // проверяем если есть место
        return false;
    }

    shelf.slots[index].reset(); // убираем книгу

    return true;
}   

int empty_count(const Bookshelf& shelf) {
    int count = 0; // счётчик

    for (const auto& slot : shelf.slots) { // проходим весь список
        if (!slot.has_value()) { // если нет знаения то ++
            count++;
        }
    }

    return count; // вернём значение счётчика
}

void print_shelf(const Bookshelf& shelf) { // вывод полки
    for (std::size_t i = 0; i < shelf.slots.size(); i++) { // пройтись по всму списку книг
        std::cout << "[" << i << "] "; // индекс вывести

        if (shelf.slots[i].has_value()) { 
            std::cout << shelf.slots[i]->title; //если книга есть то написать название
        } else {
            std::cout << "Empty"; // иначе пусто!
        }

        std::cout << '\n';
    }
}

int main() {
    Bookshelf shelf{}; // создать объект книга

    shelve_book(&shelf, 0, Book{"History"});
    shelve_book(&shelf, 3, Book{"Physics"});

    std::cout << "Initial bookshelf:\n";
    print_shelf(shelf);

    shelve_book(&shelf, 2, Book{"Atlas"});
    take_book(shelf, 0);

    std::cout << "\nFinal bookshelf:\n";
    print_shelf(shelf);

    std::cout << "\nEmpty slots: "
              << empty_count(shelf) << '\n';

    return 0;
}