#include <iostream>
#include <array>
#include <optional>
#include <string_view>
#include <cassert>
#include <cstddef>

enum class AttractionType {
    Carousel,
    Cars,
    Ship
};

struct Client
{
    std::string_view name;
    std::array<AttractionType, 3> preferences; // 3 аттракциона в порядке предпочтения
    int visitsLeft = 4; // сколько раз ещё может покататься клиент
    std::optional<AttractionType> lastRide = std::nullopt; // где катался в последний раз
    std::optional<AttractionType> currentRide = std::nullopt; // где катается сейчас
};

struct Attraction
{
    AttractionType type;
    std::string_view name;
    Client* client = nullptr; // если nullptr то аттракцион свободен
};

struct Park
{
    std::array<Client*, 4> clients{}; // 4 указателя на клиентов
    std::array<Attraction, 3> attractions{}; // 3 аттракциона как объекты
};

bool client_done(const Client& client)
{
    return client.visitsLeft == 0; // если больше нет посещений
}

bool is_riding(const Client& client)
{
    return client.currentRide.has_value(); // если есть значение то клиент уже катается
}

bool is_attraction_free(const Attraction& attraction)
{
    if (attraction.client == nullptr)
        return true;

    return false;
}

bool can_visit(const Client& client, const Attraction& attraction)
{
    return !client_done(client) && // остались ли посещения
           !is_riding(client) && // не катается ли уже клиент
           is_attraction_free(attraction) && // свободен ли аттракцион
           client.lastRide != attraction.type; // не катался ли на нём до этого
}

Attraction* find_attraction(Park& park, const Client& client)
{
    for (auto preference : client.preferences) { // сначала проходим по предпочтениям клиента
        for (auto& attraction : park.attractions) { // ищем нужный тип среди аттракционов
            if (attraction.type == preference && can_visit(client, attraction))
                return &attraction; // возвращаем адрес самого аттракциона
        }
    }

    return nullptr; // если ничего подходящего нет, клиент будет ждать
}

void start_ride(Client& client, Attraction& attraction)
{
    assert(can_visit(client, attraction)); // можем ли посадить клиента

    attraction.client = &client; // записываем адрес клиента в аттракцион
    client.currentRide = attraction.type; // записываем где сейчас катается клиент

    std::cout << client.name << " starts riding " << attraction.name << '\n';
}

void assign_clients(Park& park)
{
    for (auto* client : park.clients) { // проходим по указателям на клиентов
        if (client == nullptr)
            continue;

        if (client_done(*client) || is_riding(*client)) // *client потому что функции принимают объект по ссылке
            continue;

        Attraction* attraction = find_attraction(park, *client);

        if (attraction != nullptr) {
            start_ride(*client, *attraction); // разыменовываем оба указателя
        } else {
            std::cout << client->name << " is waiting\n";
        }
    }
}

void finish_ride(Attraction& attraction)
{
    if (attraction.client == nullptr) // если никто не катается то нечего заканчивать
        return;

    Client* client = attraction.client;
    assert(client->visitsLeft > 0);
    assert(client->currentRide == attraction.type);

    client->visitsLeft--; // одно посещение закончилось
    client->lastRide = client->currentRide; // запоминаем где катался
    client->currentRide.reset(); // теперь клиент нигде не катается
    attraction.client = nullptr; // освобождаем аттракцион, а не удаляем клиента

    std::cout << client->name << " finished riding " << attraction.name
              << ", visits left: " << client->visitsLeft << '\n';

    if (client_done(*client))
        std::cout << client->name << " leaves the park\n";
}

void tick_all_attractions(Park& park)
{
    for (auto& attraction : park.attractions) { // заканчиваем все поездки прошлого тика
        finish_ride(attraction);
    }
}

bool park_done(const Park& park)
{
    for (const auto* client : park.clients) {
        if (client != nullptr && (!client_done(*client) || is_riding(*client)))
            return false; // если хотя бы один клиент ещё не закончил
    }

    return true; // все использовали свои посещения
}

int main()
{
    Client client1{
        "Alice",
        {AttractionType::Carousel,
         AttractionType::Cars,
         AttractionType::Ship}
    };

    Client client2{
        "Bob",
        {AttractionType::Cars,
         AttractionType::Ship,
         AttractionType::Carousel}
    };

    Client client3{
        "David",
        {AttractionType::Ship,
         AttractionType::Carousel,
         AttractionType::Cars}
    };

    Client client4{
        "Max",
        {AttractionType::Carousel,
         AttractionType::Ship,
         AttractionType::Cars}
    };

    Park park{};

    park.clients = {
        &client1,
        &client2,
        &client3,
        &client4
    };

    park.attractions = {
        Attraction{AttractionType::Carousel, "Carousel"},
        Attraction{AttractionType::Cars, "Cars"},
        Attraction{AttractionType::Ship, "Ship"}
    };

    int time = 0;

    while (!park_done(park)) {
        time++;
        std::cout << "\nTick: " << time << '\n';

        tick_all_attractions(park); // сначала освобождаем аттракционы
        assign_clients(park); // потом сажаем клиентов на свободные места
    }

    std::cout << "\nAll clients have left the park!\n";
    std::cout << "Total ticks: " << time << '\n';

    return 0;
}