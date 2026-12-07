#include <array>
#include <iostream>
#include <limits>

const int BOARD_SIZE = 10;

enum class Cell {
    Empty,
    Ship,
    Hit,
    Miss
};

struct Board
{
    std::array<std::array<Cell, BOARD_SIZE>, BOARD_SIZE> cell{}; // поле 10 на 10
};

struct Player
{
    int number; // номер игрока
    int shotsLeft = 0; // сколько выстрелов осталось
};

void print_board(const Board& board, bool hideShip)
{
    std::cout << "  0123456789\n"; // индексы столбцов
    int row = 0;
    for (auto& rows : board.cell) {
        std::cout << row++ << ' '; // индекс строки
        for (auto& c_cell : rows) {
            if (c_cell == Cell::Empty)
                std::cout << '.';
            if (c_cell == Cell::Hit)
                std::cout << 'x';
            if (c_cell == Cell::Miss)
                std::cout << 'o';
            if (c_cell == Cell::Ship) {
                if (hideShip) // если смотрим на поле противника, не показываем корабль
                    std::cout << '.';
                else
                    std::cout << '#';
            }
        }
        std::cout << '\n';
    }
}

bool is_inside_board(int row, int col)
{
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

bool can_place_ship(const Board& board, int row, int col, int length, bool horizontal)
{
    if (length < 1 || length > BOARD_SIZE)
        return false;
    if (!is_inside_board(row, col))
        return false;

    for (int i = 0; i < length; ++i)
    {
        int deckRow = row;
        int deckCol = col;
        if (horizontal)
            deckCol += i; // если горизонтально двигаемся по столбцам
        else
            deckRow += i; // иначе по строкам

        if (!is_inside_board(deckRow, deckCol)) // влезает ли эта часть корабля
            return false;
        if (board.cell[deckRow][deckCol] != Cell::Empty)
            return false;

        for (int rowOffset = -1; rowOffset <= 1; ++rowOffset) {
            for (int colOffset = -1; colOffset <= 1; ++colOffset) {
                int neighborRow = deckRow + rowOffset;
                int neighborCol = deckCol + colOffset;

                if (!is_inside_board(neighborRow, neighborCol))
                    continue; // если соседняя ячейка за полем то пропускаем
                if (board.cell[neighborRow][neighborCol] == Cell::Ship)
                    return false; // рядом уже есть корабль
            }
        }
    }
    return true;
}

bool place_ship(Board& board, int row, int col, int length, bool horizontal)
{
    if (!can_place_ship(board, row, col, length, horizontal))
        return false;

    for (int i = 0; i < length; ++i)
    {
        int deckRow = row;
        int deckCol = col;
        if (horizontal)
            deckCol += i;
        else
            deckRow += i;

        board.cell[deckRow][deckCol] = Cell::Ship; // ставим каждую часть корабля
    }
    return true;
}

enum class ShotRes {
    OutOfBounds,
    AlreadyShot,
    Miss,
    Hit,
    Sunk
};

bool is_ship_sunk(const Board& board, int row, int col)
{
    struct Direction
    {
        int rowStep;
        int colStep;
    };

    constexpr Direction directions[] = {
        {-1, 0}, // вверх
        { 1, 0}, // вниз
        { 0,-1}, // влево
        { 0, 1}  // вправо
    };

    for (const Direction& direction : directions)
    {
        int checkRow = row + direction.rowStep;
        int checkCol = col + direction.colStep;

        while (is_inside_board(checkRow, checkCol))
        {
            Cell cell = board.cell[checkRow][checkCol];
            if (cell == Cell::Ship)
                return false; // ещё есть целая часть корабля

            if (cell == Cell::Empty || cell == Cell::Miss)
                break; // дальше корабля уже нет
            if (cell == Cell::Hit)
            {
                checkCol += direction.colStep;
                checkRow += direction.rowStep; // идём дальше в том же направлении
            }
        }
    }
    return true;
}

ShotRes shoot(Board& board, int row, int col)
{
    if (!is_inside_board(row, col))
        return ShotRes::OutOfBounds;

    Cell& target = board.cell[row][col]; // ссылка на ячейку, чтобы изменить саму ячейку

    if (target == Cell::Empty) {
        target = Cell::Miss;
        return ShotRes::Miss;
    }

    if (target == Cell::Ship) {
        target = Cell::Hit;
        if (is_ship_sunk(board, row, col))
            return ShotRes::Sunk;
        else
            return ShotRes::Hit;
    }
    return ShotRes::AlreadyShot;
}

bool has_ships_remaining(const Board& board)
{
    for (auto& rows : board.cell) {
        for (auto& c_cell : rows) {
            if (c_cell == Cell::Ship)
                return true; // нашли хотя бы одну целую часть
        }
    }
    return false;
}

void update_shots(Player& player, ShotRes result)
{
    if (player.shotsLeft == 0)
        return;
    if (result == ShotRes::OutOfBounds || result == ShotRes::AlreadyShot)
        return; // если выстрел неправильный то не отнимаем ход
    if (result == ShotRes::Hit || result == ShotRes::Sunk)
        ++player.shotsLeft; // добавляем ещё один выстрел

    --player.shotsLeft; // вычитаем выстрел который сделали
}

bool pass_turn(int playerNumber)
{
    for (int i = 0; i < 40; ++i)
        std::cout << '\n'; // убираем предыдущее поле с видимой части консоли

    std::cout << "Player " << playerNumber << ", press Enter when ready.\n";
    return std::cin.get() != std::char_traits<char>::eof(); // ждём пока игрок будет готов
}

bool setup_board(Board& board, int playerNumber)
{
    std::array<int, 10> ships{4, 3, 3, 2, 2, 2, 1, 1, 1, 1}; // длина каждого корабля
    std::cout << "Player " << playerNumber << ", place your ships.\n";

    for (int length : ships) {
        while (true) { // пока не получилось поставить этот корабль
            print_board(board, false);
            int row, col, horizontal;
            std::cout << "Ship length: " << length << '\n';
            std::cout << "Enter row, col and direction (1 = horizontal, 0 = vertical): ";

            if (!(std::cin >> row >> col >> horizontal)) {
                if (std::cin.eof() || std::cin.bad())
                    return false; // если ввод закончился, выходим из игры
                std::cin.clear(); // сбрасываем ошибку ввода
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Error: enter numbers.\n";
                continue;
            }
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            if (horizontal != 0 && horizontal != 1) {
                std::cout << "Error: direction must be 0 or 1.\n";
                continue;
            }
            if (place_ship(board, row, col, length, horizontal == 1))
                break; // получилось, идём к следующему кораблю

            std::cout << "Cannot place ship here.\n";
        }
    }
    return true;
}

void play_game(Board& firstBoard, Board& secondBoard)
{
    std::array<Player, 2> players{Player{1}, Player{2}};
    int currentPlayer = 0; // индекс игрока в массиве, начинаем с первого

    while (has_ships_remaining(firstBoard) && has_ships_remaining(secondBoard))
    {
        Player& player = players[currentPlayer]; // ссылка на самого игрока, а не его копию
        Board& targetBoard = (currentPlayer == 0) ? secondBoard : firstBoard;
        player.shotsLeft = 1; // в начале хода у нас один выстрел

        if (!pass_turn(player.number))
            return;

        while (player.shotsLeft > 0) {
            std::cout << "\nPlayer " << player.number << " turn\n";
            print_board(targetBoard, true); // показываем только попадания и промахи противника

            int n, m;
            std::cout << "Enter row and col (0-9): ";
            if (!(std::cin >> n >> m)) {
                if (std::cin.eof() || std::cin.bad())
                    return;
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Error: enter numbers.\n";
                continue;
            }
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            ShotRes result = shoot(targetBoard, n, m); // стреляем только один раз и сохраняем результат

            if (result == ShotRes::AlreadyShot || result == ShotRes::OutOfBounds) {
                std::cout << "Error: invalid shot.\n";
                continue; // возвращаемся в начало цикла, игрок тот же
            }

            update_shots(player, result);

            if (result == ShotRes::Miss)
                std::cout << "Miss!\n";
            if (result == ShotRes::Hit)
                std::cout << "Hit!\n";
            if (result == ShotRes::Sunk)
                std::cout << "Ship sunk!\n";

            if (!has_ships_remaining(targetBoard)) {
                print_board(targetBoard, true);
                std::cout << "Player " << player.number << " wins!\n";
                return; // если кораблей больше нет, выходим из функции и игра закончена
            }
        }

        // после промаха перед сменой игрока даём посмотреть результат
        print_board(targetBoard, true);
        std::cout << "Press Enter to end your turn.\n";
        if (std::cin.get() == std::char_traits<char>::eof())
            return;

        currentPlayer = (currentPlayer == 0) ? 1 : 0; // меняем индекс игрока с 0 на 1 или наоборот
    }
}

int main()
{
    Board firstBoard{};
    Board secondBoard{};

    if (!setup_board(firstBoard, 1)) // расстановка кораблей первого игрока
        return 0;
    if (!pass_turn(2))
        return 0;
    if (!setup_board(secondBoard, 2)) // расстановка кораблей второго игрока
        return 0;

    play_game(firstBoard, secondBoard); // запускаем саму игру

    return 0;
}
