#pragma once
#include <algorithm>
#include <random>
#include <string>
#include <vector>

// Разбор промпта и построение уровня. От игры этот файл не зависит.
namespace gen {

struct Obj {
    int id;
    float x, y;
};

struct Color {
    int r, g, b;
};

struct Settings {
    int theme = 0;
    int difficulty = 1;          // 0 easy, 1 normal, 2 hard, 3 demon
    int length = 200;            // в блоках
    std::vector<char> modes;     // c = куб, s = корабль, u = нло, w = волна
};

struct Level {
    std::vector<Obj> objects;
    Color background;
    std::string summary;
};

// Маленькие буквы: латиница и кириллица в UTF-8
inline std::string lower(std::string s) {
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = s[i];
        if (c >= 'A' && c <= 'Z') s[i] = c + 32;
        else if (c == 0xD0 && i + 1 < s.size()) {
            unsigned char n = s[i + 1];
            if (n >= 0x90 && n <= 0x9F) s[i + 1] = n + 0x20;
            else if (n >= 0xA0 && n <= 0xAF) { s[i] = char(0xD1); s[i + 1] = n - 0x20; }
            else if (n == 0x81) { s[i] = char(0xD1); s[i + 1] = char(0x91); }
            i++;
        }
    }
    return s;
}

inline bool has(std::string const& s, std::initializer_list<char const*> words) {
    for (auto w : words)
        if (s.find(w) != std::string::npos) return true;
    return false;
}

inline Settings parse(std::string const& prompt) {
    std::string p = lower(prompt);
    Settings s;

    if (has(p, {"fire", "lava", "огонь", "огнен", "лава", "адск"}) && !has(p, {"лед", "ледян"})) s.theme = 1;
    if (has(p, {"ice", "snow", "лед", "лёд", "ледян", "снег", "зим"})) s.theme = 2;
    if (has(p, {"space", "космос", "косми", "звезд"})) s.theme = 3;
    if (has(p, {"neon", "неон"})) s.theme = 4;
    if (has(p, {"forest", "лес", "природ"})) s.theme = 5;
    if (has(p, {"dark", "темн", "тёмн", "ночь", "мрач"})) s.theme = 6;

    if (has(p, {"easy", "легк", "лёгк", "изи", "прост"})) s.difficulty = 0;
    if (has(p, {"hard", "сложн", "хард", "трудн"})) s.difficulty = 2;
    if (has(p, {"demon", "демон", "extreme", "экстрим"})) s.difficulty = 3;

    if (has(p, {"short", "коротк", "мини", "маленьк"})) s.length = 100;
    if (has(p, {"long", "длинн", "больш"})) s.length = 450;

    if (has(p, {"ship", "корабл", "шип"})) s.modes.push_back('s');
    if (has(p, {"ufo", "нло", "уфо"})) s.modes.push_back('u');
    if (has(p, {"wave", "волн", "вейв"})) s.modes.push_back('w');
    // «шипы» это препятствие, а не корабль
    if (has(p, {"шипы", "шипов", "шипами"}) && !has(p, {"корабл", "ship"}))
        s.modes.erase(std::remove(s.modes.begin(), s.modes.end(), 's'), s.modes.end());
    return s;
}

inline Level build(Settings const& s, int startColumn, unsigned seed) {
    std::mt19937 rng(seed);
    auto rnd = [&](int a, int b) { return a + int(rng() % unsigned(b - a + 1)); };

    static const Color colors[] = {
        {40, 60, 140}, {150, 35, 10}, {90, 170, 230}, {25, 10, 55},
        {120, 0, 150}, {20, 90, 45}, {12, 12, 18},
    };
    static const char* themeNames[] = {"классика", "огонь", "лёд", "космос", "неон", "лес", "тьма"};
    static const char* diffNames[] = {"easy", "normal", "hard", "demon"};

    Level out;
    out.background = colors[s.theme];
    out.summary = std::string(themeNames[s.theme]) + ", " + diffNames[s.difficulty];

    // Центр клетки: столбец и ряд от земли
    auto put = [&](int id, int col, int row) {
        out.objects.push_back({id, col * 30.f + 15.f, row * 30.f + 15.f});
    };

    int col = startColumn;
    int end = startColumn + s.length;
    int gap = 9 - s.difficulty;  // пустое место на кубе между препятствиями

    // Декор на фоне, высоко над игроком, ни с чем не сталкивается
    auto sky = [&](int from, int to, int row) {
        static const int deco[][3] = {
            {15, 16, 17}, {50, 51, 52}, {15, 16, 17}, {50, 53, 54},
            {52, 53, 54}, {15, 17, 41}, {41, 16, 50},
        };
        for (int c = from; c < to; c += rnd(3, 6))
            put(deco[s.theme][rnd(0, 2)], c, row + rnd(0, 3));
    };

    auto cube = [&](int size) {
        int stop = col + size;
        sky(col, stop, 6);
        col += 8;
        while (col < stop) {
            int kind = rnd(0, 3);
            if (kind == 0 || kind == 1) {        // шипы: 1, 2 или 3 подряд
                int n = rnd(1, s.difficulty == 0 ? 1 : (s.difficulty == 1 ? 2 : 3));
                for (int i = 0; i < n; i++) put(8, col++, 0);
            } else if (kind == 2) {              // платформа
                int w = rnd(3, 6);
                for (int i = 0; i < w; i++) put(1, col++, 0);
            } else {                             // ступеньки
                for (int h = 0; h < 2; h++)
                    for (int i = 0; i < 3; i++, col++)
                        for (int r = 0; r <= h; r++) put(1, col, r);
            }
            int space = gap + rnd(0, 2);
            put(18 + rnd(0, 3), col + space / 2, 0);  // декоративные колючки
            col += space;
        }
    };

    // Корабль, нло и волна: коридор с колоннами снизу и сверху
    auto corridor = [&](char mode, int size) {
        int portal = mode == 's' ? 13 : (mode == 'u' ? 111 : 660);
        out.objects.push_back({portal, col * 30.f + 15.f, 45.f});
        int stop = col + size;
        col += 10;
        int hole = 7 - s.difficulty / 2 - (s.difficulty == 3 ? 1 : 0);  // высота прохода
        int step = mode == 'w' ? 9 : 8;
        int bottom = 1;
        while (col < stop - 6) {
            bottom = std::clamp(bottom + rnd(-1, 1), 0, 10 - hole);
            for (int w = 0; w < 2; w++) {
                for (int r = 0; r < bottom; r++) put(1, col + w, r);
                for (int r = bottom + hole; r < 10; r++) put(1, col + w, r);
            }
            col += step;
        }
        sky(col - size + 12, col, 11);
        col = std::max(col, stop);
        out.objects.push_back({12, col * 30.f + 15.f, (bottom + hole / 2) * 30.f + 15.f});
        col += 6;  // место, чтобы куб приземлился
    };

    if (s.modes.empty()) {
        cube(s.length);
    } else {
        int part = std::max(40, s.length / int(s.modes.size() * 2 + 1));
        size_t i = 0;
        cube(part);
        while (col < end) {
            corridor(s.modes[i++ % s.modes.size()], part);
            cube(part);
        }
    }
    return out;
}

}
