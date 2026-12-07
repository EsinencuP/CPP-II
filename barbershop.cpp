 #include <iostream>
#include <array>
#include <optional>
#include <string_view>
#include <cassert>
#include <cstddef>

struct MinutesLeft
{
    int value; // сколько минут осталось стричь клиента
};

struct Client
{
    std::string_view label; // имя клиента
    MinutesLeft haircutComp; // остаток стрижки
};

struct Worker
{
    Client* linkClient = nullptr; // если nullptr, то мастер свободен
};

struct Shop
{
    std::array<Client*, 4> queue{}; // 4 указателя как 4 места для клиентов
    std::array<Worker, 2> workers{}; // 2 мастера как объекты
};

Client** find_free_slot(Shop& shop)
{
    for (auto& queue : shop.queue) { // queue это один элемент, а shop.queue весь массив
        if (queue == nullptr) // если нашли свободное место
            return &queue; // возвращаем адрес ячейки, а не самого клиента
    }

    return nullptr; // если нет свободных мест
}

enum class AddClientResult
{
    Added,
    FailedQueueFull
};

AddClientResult add_client(Shop& shop, Client* client)
{
    assert(client != nullptr); // существует ли клиент
    Client** slot = find_free_slot(shop); // ищем куда его поставить
    if (slot == nullptr) {
        return AddClientResult::FailedQueueFull; // очередь полная
    }

    *slot = client; // записываем указатель на клиента в саму ячейку

    return AddClientResult::Added;
}

Client** find_taken_slot(Shop& shop)
{
    for (auto& queue : shop.queue)
    {
        if (queue != nullptr) // ищем первое занятое место
            return &queue; 
    }

    return nullptr; // клиентов в очереди нет
}

Client* take_first_waiting(Shop& shop)
{
    Client** spot = find_taken_slot(shop);

    if (spot == nullptr)
        return nullptr;

    Client* client = *spot; // разыменовываем Client**, получаем Client*

    *spot = nullptr; // spot = nullptr очистит сам указатель, а нам нужно очистить ячейку в очереди

    return client; // возвращаем клиента которого взяли из очереди
}

void assign_workers(Shop& shop)
{
    for (auto& worker : shop.workers) {
        if (worker.linkClient == nullptr) { // если мастер свободен
            worker.linkClient = take_first_waiting(shop); // берём первого клиента из очереди
        }
    }
}

void cut_one_minute(MinutesLeft* minutes)
{
    assert(minutes != nullptr); // существует ли объект
    assert(minutes->value > 0); // есть ли ещё что стричь
    minutes->value--; // минус одна минута
}

bool client_done(const Client& client)
{
    return client.haircutComp.value == 0; // через . опускаемся до нужного уровня полей
}

enum class TickResult
{
    Idle,
    Working,
    Finished
};

TickResult tick_worker(Worker& worker)
{
    if (worker.linkClient == nullptr)
        return TickResult::Idle; // мастер свободен

    assert(worker.linkClient->haircutComp.value >= 0); // время не может быть отрицательным

    if (worker.linkClient->haircutComp.value > 0) { // если ещё есть что стричь
        cut_one_minute(&worker.linkClient->haircutComp); // функция принимает указатель, поэтому берём адрес через &
    }

    // worker.linkClient - доступ к полю через объект
    // linkClient это поинтер, поэтому дальше используем ->

    bool r = client_done(*worker.linkClient); // функция принимает клиента по ссылке, поэтому разыменовываем поинтер через *

    if (r) {
        worker.linkClient = nullptr; // клиент готов, освобождаем мастера
        return TickResult::Finished;
    } else {
        return TickResult::Working; // иначе мастер ещё работает
    }
}

void tick_all_workers(Shop& shop)
{
    for (auto& worker : shop.workers) { // проходим по всем мастерам
        tick_worker(worker);
    }
}

bool has_waiting_clients(const Shop& shop)
{
    for (auto& queue : shop.queue) {
        if (queue != nullptr) // если есть хотя бы один клиент в очереди
            return true;
    }
    return false;
}

bool has_busy_workers(const Shop& shop)
{
    for (auto& worker : shop.workers) {
        if (worker.linkClient != nullptr) // если хотя бы один мастер занят
            return true;
    }
    return false;
}

bool shop_done(const Shop& shop)
{
    return !has_busy_workers(shop) &&
           !has_waiting_clients(shop); // если никто не стрижётся и очередь пустая
}

int main()
{
    Client client1{"Alice", {2}};
    Client client2{"Bob", {3}};
    Client client3{"David", {4}};
    Client client4{"Max", {1}};

    Shop shop{};

    add_client(shop, &client1); // передаём адреса клиентов, а не их копии
    add_client(shop, &client2);
    add_client(shop, &client3);
    add_client(shop, &client4);

    int time = 0; // счётчик минут

    while (!shop_done(shop)) // пока есть клиенты в очереди или заняты мастера
    {
        assign_workers(shop); // распределяем клиентов по мастерам
        tick_all_workers(shop); // проходит одна минута у всех мастеров

        time++;

        std::cout << "Minute: " << time << '\n';
    }

    std::cout << "\nAll clients have been served!\n";
    std::cout << "Total time: " << time << " minutes\n";

    return 0;
}