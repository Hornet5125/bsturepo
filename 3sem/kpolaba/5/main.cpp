#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <limits>
#include <algorithm>
#include <filesystem>
#include <system_error>
#include <random>
#include <chrono>
#include <cmath>
using namespace std;
enum MainMenuId {
    menu_start = 1,
    menu_load,
    menu_delete,
    menu_constructor,
    menu_rating,
    menu_settings,
    menu_about,
    menu_exit
};
enum SettingsMenuId {
    set_difficulty = 1,
    set_duration,
    set_reset,
    set_back
};
enum StableMenuId {
    stable_horses = 1,
    stable_train,
    stable_care,
    stable_jockey,
    stable_race,
    stable_buy,
    stable_save,
    stable_exit
};
static mt19937& rng() {
    static mt19937 gen(static_cast<unsigned>(
        chrono::steady_clock::now().time_since_epoch().count()));
    return gen;
}
int random_int(int lo, int hi) {
    if (hi < lo) {
        swap(lo, hi);
    }
    uniform_int_distribution<int> dist(lo, hi);
    return dist(rng());
}
bool chance(int percent) {
    return random_int(1, 100) <= percent;
}
int read_int(int min, int max) {
    int v;
    while (!(cin >> v) || v < min || v > max) {
        if (cin.eof()) {
            cout << "\nКонец ввода.\n";
            exit(0);
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Неверный ввод, повторите: ";
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return v;
}
string trim_copy(const string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) {
        return "";
    }
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}
string read_line(const string& prompt, const string& fallback = "") {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        return fallback;
    }
    s = trim_copy(s);
    return s.empty() ? fallback : s;
}
vector<string> split_text(const string& text, char delimiter) {
    vector<string> parts;
    string current;
    for (char c : text) {
        if (c == delimiter) {
            parts.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    parts.push_back(current);
    return parts;
}
int text_to_int(const string& text, int fallback) {
    try {
        size_t used = 0;
        int value = stoi(text, &used);
        if (used != text.size()) {
            return fallback;
        }
        return value;
    } catch (...) {
        return fallback;
    }
}
string sanitize_name(const string& raw) {
    string s = trim_copy(raw);
    for (char& c : s) {
        if (c == '|' || c == '=') {
            c = ' ';
        }
    }
    s = trim_copy(s);
    if (s.empty()) {
        s = "Без имени";
    }
    if (s.size() > 60) {
        s = s.substr(0, 60);
    }
    return s;
}
class Settings {
    public:
        static const int min_duration = 15;
        static const int max_duration = 60;
        static const int default_duration = 30;
        Settings() {
            load();
        }
        int difficulty_index() {
            size_t idx = 0;
            char* end = nullptr;
            long n = strtol(diff.c_str(), &end, 10);
            if (end != diff.c_str() && *end == '\0' && n >= 1) {
                idx = (size_t)(n - 1);
            }
            if (idx < diffs.size()) {
                return (int)(idx + 1);
            }
            return 1;
        }
        string difficulty_name() {
            int idx = difficulty_index();
            if (idx >= 1 && (size_t)idx <= diffs.size()) {
                return diffs[idx - 1];
            }
            return diff;
        }
        int duration() {
            return dura;
        }
        const vector<string>& difficulties() {
            return diffs;
        }
        bool set_diff(const string& value) {
            for (size_t i = 0; i < diffs.size(); ++i) {
                if (diffs[i] == value) {
                    diff = to_string(i + 1);
                    return true;
                }
            }
            return false;
        }
        bool set_dura(int value) {
            if (value < min_duration || value > max_duration) {
                return false;
            }
            dura = value;
            return true;
        }
        void write_defaults_file(const string& d, int du) {
            ofstream f("defaults.txt");
            if (!f) return;
            f << "difficulty = " << d  << "\n";
            f << "duration = "   << du << "\n";
        }
        void reset() {
            ensure_difficulties_file();
            load_difficulties();
            string d = default_difficulty();
            write_defaults_file(d, default_duration);
            load_defaults();
            diff = d;
            dura = default_duration;
        }
        void save() {
            ofstream f("settings.txt");
            if (!f) {
                return;
            }
            f << "difficulty = " << diff << "\n";
            f << "duration = " << dura << "\n";
        }
    private:
        vector<string> diffs;
        string diff;
        int dura = default_duration;
        void write_difficulties_file() {
            ofstream f("difficulties.txt");
            if (!f) return;
            f << "Лёгкая\n";
            f << "Средняя\n";
            f << "Сложная\n";
        }
        string default_difficulty() {
            return diffs.empty() ? "" : "2";
        }
        void ensure_defaults_file(const string& d, int du) {
            ifstream check("defaults.txt");
            if (check.good()) {
                return;
            }
            write_defaults_file(d, du);
        }
        void ensure_difficulties_file() {
            ifstream check("difficulties.txt");
            if (check.good()) return;
            write_difficulties_file();
        }
        static string trim(const string& s) {
            size_t a = s.find_first_not_of(" \t\r\n");
            size_t b = s.find_last_not_of(" \t\r\n");
            return a == string::npos ? "" : s.substr(a, b - a + 1);
        }
        static void parse_line(const string& line, string& k, string& v) {
            size_t pos = line.find('=');
            if (pos == string::npos) {
                k.clear();
                v.clear();
                return;
            }
            k = trim(line.substr(0, pos));
            v = trim(line.substr(pos + 1));
        }
        void load_difficulties() {
            diffs.clear();
            ifstream f("difficulties.txt");
            string line;
            while (getline(f, line)) {
                if (line.empty()) continue;
                if (find(diffs.begin(), diffs.end(), line) == diffs.end()) {
                    diffs.push_back(line);
                }
            }
        }
        void load_defaults() {
            ifstream f("defaults.txt");
            string line, k, v;
            dura = default_duration;
            diff = default_difficulty();
            while (std::getline(f, line)) {
                parse_line(line, k, v);
                if (k == "difficulty") {
                    char* end = nullptr;
                    long n = strtol(v.c_str(), &end, 10);
                    if (end != v.c_str() && *end == '\0'
                        && n >= 1 && n <= (long)diffs.size()) {
                        diff = to_string(n);
                    }
                } else if (k == "duration") {
                    char* end = nullptr;
                    long d = strtol(v.c_str(), &end, 10);
                    if (end != v.c_str() && *end == '\0'
                        && d >= min_duration && d <= max_duration) {
                        dura = (int)d;
                    }
                }
            }
        }
        void load_settings() {
            ifstream f("settings.txt");
            string line, k, v;
            while (std::getline(f, line)) {
                parse_line(line, k, v);
                if (k == "difficulty") {
                    char* end = nullptr;
                    long n = strtol(v.c_str(), &end, 10);
                    if (end != v.c_str() && *end == '\0'
                        && n >= 1 && n <= (long)diffs.size()) {
                        diff = to_string(n);
                    }
                } else if (k == "duration") {
                    char* end = nullptr;
                    long d = strtol(v.c_str(), &end, 10);
                    if (end != v.c_str() && *end == '\0'
                        && d >= min_duration && d <= max_duration) {
                        dura = (int)d;
                    }
                }
            }
        }
        void load() {
            ensure_difficulties_file();
            load_difficulties();
            ensure_defaults_file(default_difficulty(), default_duration);
            load_defaults();
            load_settings();
        }
};
string segments_word(int count) {
    int mod100 = count % 100;
    int mod10 = count % 10;
    if (mod100 >= 11 && mod100 <= 14) {
        return "отрезков";
    }
    if (mod10 == 1) {
        return "отрезок";
    }
    if (mod10 >= 2 && mod10 <= 4) {
        return "отрезка";
    }
    return "отрезков";
}
struct SaveEntry {
    string name;
    filesystem::path path;
};
string clean_save_name(const string& raw) {
    string s = trim_copy(raw);
    for (char& c : s) {
        if (c == '\n' || c == '\r' || c == '\t') {
            c = ' ';
        }
    }
    s = trim_copy(s);
    return s.empty() ? "Без названия" : s;
}
vector<SaveEntry> scan_saves() {
    vector<SaveEntry> saves;
    error_code ec;
    if (!filesystem::exists("saves", ec)) {
        return saves;
    }
    filesystem::directory_iterator it("saves", ec);
    filesystem::directory_iterator end;
    while (!ec && it != end) {
        const filesystem::directory_entry& entry = *it;
        error_code file_ec;
        if (entry.is_regular_file(file_ec) &&
            entry.path().extension().string() == ".sav") {
            string name;
            ifstream file(entry.path().string());
            string line;
            while (getline(file, line)) {
                size_t pos = line.find('=');
                if (pos == string::npos) {
                    continue;
                }
                string key = trim_copy(line.substr(0, pos));
                string value = trim_copy(line.substr(pos + 1));
                if (key == "name") {
                    name = value;
                    break;
                }
            }
            if (name.empty()) {
                name = entry.path().stem().string();
            }
            saves.push_back({name, entry.path()});
        }
        it.increment(ec);
    }
    sort(saves.begin(), saves.end(), [](const SaveEntry& a, const SaveEntry& b) {
        return a.name < b.name;
    });
    return saves;
}
void print_save_list(const vector<SaveEntry>& saves) {
    for (int i = 0; i < (int)saves.size(); ++i) {
        cout << "  " << i + 1 << ". " << saves[i].name << "\n";
    }
}
void delete_save_interactive() {
    vector<SaveEntry> saves = scan_saves();
    if (saves.empty()) {
        cout << "Сохранений пока нет.\n";
        return;
    }
    cout << "\n--- Удаление сохранения ---\n";
    print_save_list(saves);
    cout << "Выберите сохранение (0 — назад): ";
    int choice = read_int(0, (int)saves.size());
    if (choice == 0) {
        return;
    }
    const SaveEntry& entry = saves[(size_t)choice - 1];
    cout << "Удалить сохранение «" << entry.name << "»? 1 — да, 0 — нет: ";
    if (read_int(0, 1) == 0) {
        return;
    }
    error_code ec;
    if (filesystem::remove(entry.path, ec)) {
        cout << "Сохранение «" << entry.name << "» удалено.\n";
    } else {
        cout << "Не удалось удалить сохранение.\n";
    }
}
filesystem::path new_save_path() {
    error_code ec;
    filesystem::create_directories("saves", ec);
    auto stamp = chrono::system_clock::now().time_since_epoch().count();
    filesystem::path path =
        filesystem::path("saves") / ("save_" + to_string(stamp) + ".sav");
    int suffix = 1;
    error_code exists_ec;
    while (filesystem::exists(path, exists_ec)) {
        exists_ec.clear();
        path = filesystem::path("saves") /
               ("save_" + to_string(stamp) + "_" + to_string(suffix) + ".sav");
        ++suffix;
    }
    return path;
}
enum class Stat {
    Speed = 0,
    Stamina = 1,
    Control = 2
};
const char* stat_name(Stat stat) {
    switch (stat) {
        case Stat::Speed:   return "скорость";
        case Stat::Stamina: return "выносливость";
        case Stat::Control: return "контроль";
    }
    return "?";
}
const char* stat_title(Stat stat) {
    switch (stat) {
        case Stat::Speed:   return "Скорость";
        case Stat::Stamina: return "Выносливость";
        case Stat::Control: return "Контроль";
    }
    return "?";
}
Stat jockey_training_stat(int menu_choice) {
    switch (menu_choice) {
        case 1:  return Stat::Control;
        case 2:  return Stat::Stamina;
        default: return Stat::Speed;
    }
}
enum class Bonus {
    Whirlwind = 0,
    IronStamina,
    Stubborn,
    Sprinter,
    Closer,
    Proud,
    Sensitive,
    Lucky
};
const char* bonus_name(Bonus bonus) {
    switch (bonus) {
        case Bonus::Whirlwind:   return "Вихрь";
        case Bonus::IronStamina: return "Несгибаемая выносливость";
        case Bonus::Stubborn:    return "Упрямец";
        case Bonus::Sprinter:    return "Спринтер";
        case Bonus::Closer:      return "Финишёр";
        case Bonus::Proud:       return "Гордец";
        case Bonus::Sensitive:   return "Чуткий";
        case Bonus::Lucky:       return "Везунчик";
    }
    return "?";
}
const char* bonus_description(Bonus bonus) {
    switch (bonus) {
        case Bonus::Whirlwind:
            return "+2 к проверкам скорости.";
        case Bonus::IronStamina:
            return "Расход энергии в гонке снижен вдвое.";
        case Bonus::Stubborn:
            return "Один раз за гонку можно перебросить проваленную проверку.";
        case Bonus::Sprinter:
            return "+3 к проверкам на первых двух отрезках гонки.";
        case Bonus::Closer:
            return "+3 к проверкам на последних двух отрезках гонки.";
        case Bonus::Proud:
            return "+3 к проверкам, пока лошадь не лидирует.";
        case Bonus::Sensitive:
            return "Жокей даёт двойной бонус к проверкам контроля.";
        case Bonus::Lucky:
            return "Критический успех на 19-20 и +1 ко всем проверкам.";
    }
    return "?";
}
vector<Bonus> all_bonuses() {
    return {
        Bonus::Whirlwind,
        Bonus::IronStamina,
        Bonus::Stubborn,
        Bonus::Sprinter,
        Bonus::Closer,
        Bonus::Proud,
        Bonus::Sensitive,
        Bonus::Lucky
    };
}
void split_total(int total, int& a, int& b, int& c) {
    total = clamp(total, 9, 60);
    a = clamp(total / 3 + random_int(-2, 2), 2, 20);
    b = clamp(total / 3 + random_int(-2, 2), 2, 20);
    c = total - a - b;
    while (c > 20) {
        if (a < 20) {
            ++a;
        } else if (b < 20) {
            ++b;
        } else {
            break;
        }
        --c;
    }
    while (c < 2) {
        if (a > 2) {
            --a;
        } else if (b > 2) {
            --b;
        } else {
            break;
        }
        ++c;
    }
}
class Horse {
    public:
        Horse() {
        }
        Horse(const string& name, const string& breed, Bonus bonus,
              int speed, int stamina, int control)
            : name_(name), breed_(breed), bonus_(bonus) {
            stats_[0] = clamp(speed, 1, 20);
            stats_[1] = clamp(stamina, 1, 20);
            stats_[2] = clamp(control, 1, 20);
        }
        static Horse make_candidate(const string& name, const string& breed, Bonus bonus) {
            return Horse(name, breed, bonus,
                         random_int(3, 6), random_int(3, 6), random_int(3, 6));
        }
        static Horse make_rival(const string& name, const string& breed, int total, Bonus bonus) {
            int speed = 0, stamina = 0, control = 0;
            split_total(total, speed, stamina, control);
            return Horse(name, breed, bonus, speed, stamina, control);
        }
        const string& name() const { return name_; }
        void set_name(const string& name) { name_ = name; }
        const string& breed() const { return breed_; }
        int stat(Stat stat) const { return stats_[(int)stat]; }
        void improve(Stat stat, int amount = 1) {
            int& value = stats_[(int)stat];
            value = min(20, value + amount);
        }
        int total() const {
            return stats_[0] + stats_[1] + stats_[2];
        }
        int level() const { return level_; }
        int xp() const { return xp_; }
        int xp_to_next() const { return 40 + (level_ - 1) * 30; }
        int add_xp(int amount) {
            if (amount <= 0) {
                return 0;
            }
            int levels = 0;
            xp_ += amount;
            while (xp_ >= xp_to_next()) {
                xp_ -= xp_to_next();
                ++level_;
                max_energy_ += 5;
                energy_ = max_energy_;
                mood_ = min(100, mood_ + 10);
                health_ = min(100, health_ + 5);
                int index = random_int(0, 2);
                if (stats_[index] < 20) {
                    ++stats_[index];
                }
                ++levels;
            }
            return levels;
        }
        int energy() const { return energy_; }
        int max_energy() const { return max_energy_; }
        int mood() const { return mood_; }
        int health() const { return health_; }
        void change_energy(int delta) { energy_ = clamp(energy_ + delta, 0, max_energy_); }
        void change_mood(int delta) { mood_ = clamp(mood_ + delta, 0, 100); }
        void change_health(int delta) { health_ = clamp(health_ + delta, 0, 100); }
        Bonus bonus() const { return bonus_; }
        const char* bonus_name_text() const { return bonus_name(bonus_); }
        const char* bonus_description_text() const { return bonus_description(bonus_); }
        int condition_modifier() const {
            int modifier = 0;
            if (mood_ >= 80) {
                modifier += 1;
            } else if (mood_ <= 30) {
                modifier -= 2;
            }
            if (energy_ < 30) {
                modifier -= 2;
            }
            if (health_ < 40) {
                modifier -= 1;
            }
            return modifier;
        }
        int passive_flat(Stat stat, int segment, int segments, int position) const {
            switch (bonus_) {
                case Bonus::Whirlwind:
                    return stat == Stat::Speed ? 2 : 0;
                case Bonus::Sprinter:
                    return segment < 2 ? 3 : 0;
                case Bonus::Closer:
                    return segment >= segments - 2 ? 3 : 0;
                case Bonus::Proud:
                    return position > 1 ? 3 : 0;
                case Bonus::Lucky:
                    return 1;
                default:
                    return 0;
            }
        }
        int race_energy_cost(Stat stat) const {
            int cost = 5;
            if (stat == Stat::Speed) {
                cost = 8;
            } else if (stat == Stat::Stamina) {
                cost = 4;
            }
            if (bonus_ == Bonus::IronStamina) {
                cost = (cost + 1) / 2;
            }
            return cost;
        }
        bool reroll_available() const {
            return bonus_ == Bonus::Stubborn && !reroll_used_;
        }
        void use_reroll() { reroll_used_ = true; }
        void prepare_for_race() { reroll_used_ = false; }
        void note_race(int place) {
            ++races_;
            if (place == 1) {
                ++wins_;
            }
        }
        int wins() const { return wins_; }
        int races() const { return races_; }
        Stat best_stat() const {
            if (stats_[0] >= stats_[1] && stats_[0] >= stats_[2]) {
                return Stat::Speed;
            }
            if (stats_[1] >= stats_[2]) {
                return Stat::Stamina;
            }
            return Stat::Control;
        }
        void load_state(int level, int xp, int energy, int max_energy,
                        int mood, int health, int wins, int races) {
            level_ = clamp(level, 1, 99);
            xp_ = max(0, xp);
            max_energy_ = clamp(max_energy, 50, 400);
            energy_ = clamp(energy, 0, max_energy_);
            mood_ = clamp(mood, 0, 100);
            health_ = clamp(health, 0, 100);
            wins_ = max(0, wins);
            races_ = max(0, races);
        }
    private:
        string name_ = "Без имени";
        string breed_ = "Неизвестная порода";
        int stats_[3] = {3, 3, 3};
        Bonus bonus_ = Bonus::Whirlwind;
        int level_ = 1;
        int xp_ = 0;
        int energy_ = 100;
        int max_energy_ = 100;
        int mood_ = 70;
        int health_ = 100;
        int wins_ = 0;
        int races_ = 0;
        bool reroll_used_ = false;
};
void print_horse_card(const Horse& horse) {
    cout << horse.name() << " — " << horse.breed()
         << ", уровень " << horse.level()
         << " (опыт " << horse.xp() << "/" << horse.xp_to_next() << ")\n";
    cout << "   Скорость " << horse.stat(Stat::Speed)
         << " | Выносливость " << horse.stat(Stat::Stamina)
         << " | Контроль " << horse.stat(Stat::Control) << "\n";
    cout << "   Пассивка «" << horse.bonus_name_text() << "»: "
         << horse.bonus_description_text() << "\n";
    cout << "   Энергия " << horse.energy() << "/" << horse.max_energy()
         << " | Настроение " << horse.mood()
         << " | Здоровье " << horse.health()
         << " | Побед " << horse.wins() << " из " << horse.races() << "\n";
}
const int custom_total_budget = 18;
const int custom_stat_min = 2;
const int custom_stat_max = 12;
const size_t custom_horse_limit = 12;
struct CustomHorse {
    string name;
    string breed;
    int stats[3] = {custom_stat_min, custom_stat_min, custom_stat_min};
    Bonus bonus_ = Bonus::Whirlwind;
};
Horse custom_to_horse(const CustomHorse& custom) {
    return Horse(custom.name, custom.breed, custom.bonus_,
                 custom.stats[0], custom.stats[1], custom.stats[2]);
}
void print_custom_horse_card(const CustomHorse& custom) {
    cout << custom.name << " — " << custom.breed << "\n";
    cout << "   Скорость " << custom.stats[0]
         << " | Выносливость " << custom.stats[1]
         << " | Контроль " << custom.stats[2]
         << " | Сумма " << custom.stats[0] + custom.stats[1] + custom.stats[2]
         << "\n";
    cout << "   Пассивка «" << bonus_name(custom.bonus_) << "»: "
         << bonus_description(custom.bonus_) << "\n";
}
vector<CustomHorse> load_custom_horses() {
    vector<CustomHorse> horses;
    ifstream file("custom_horses.txt");
    string line;
    while (getline(file, line) && horses.size() < custom_horse_limit) {
        line = trim_copy(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        size_t equal_pos = line.find('=');
        if (equal_pos == string::npos ||
            trim_copy(line.substr(0, equal_pos)) != "horse") {
            continue;
        }
        vector<string> parts = split_text(trim_copy(line.substr(equal_pos + 1)), '|');
        if (parts.size() != 6) {
            continue;
        }
        int speed = text_to_int(parts[2], -1);
        int stamina = text_to_int(parts[3], -1);
        int control = text_to_int(parts[4], -1);
        int bonus = text_to_int(parts[5], -1);
        if (speed < 1 || speed > 20 || stamina < 1 || stamina > 20 ||
            control < 1 || control > 20 || bonus < 0 || bonus > 7) {
            continue;
        }
        CustomHorse horse;
        horse.name = parts[0].empty() ? "Без имени" : parts[0];
        horse.breed = parts[1].empty() ? "Неизвестная порода" : parts[1];
        horse.stats[0] = speed;
        horse.stats[1] = stamina;
        horse.stats[2] = control;
        horse.bonus_ = static_cast<Bonus>(bonus);
        bool duplicate = false;
        for (const CustomHorse& existing : horses) {
            if (existing.name == horse.name) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            horses.push_back(horse);
        }
    }
    return horses;
}
bool save_custom_horses(const vector<CustomHorse>& horses) {
    ofstream file("custom_horses.txt");
    if (!file) {
        return false;
    }
    file << "# Лошади, созданные игроком в конструкторе.\n";
    for (const CustomHorse& horse : horses) {
        file << "horse = " << horse.name << "|"
             << horse.breed << "|"
             << horse.stats[0] << "|"
             << horse.stats[1] << "|"
             << horse.stats[2] << "|"
             << static_cast<int>(horse.bonus_) << "\n";
    }
    return static_cast<bool>(file);
}
bool create_custom_horse_interactive() {
    cout << "\n--- Создание лошади ---\n";
    cout << "У вас " << custom_total_budget << " очков характеристик.\n";
    cout << "Минимум " << custom_stat_min << " и максимум " << custom_stat_max
         << " в каждой характеристике.\n";
    vector<CustomHorse> horses = load_custom_horses();
    if (horses.size() >= custom_horse_limit) {
        cout << "Достигнут лимит: в конструкторе уже "
             << custom_horse_limit << " лошадей.\n";
        return false;
    }
    string name = sanitize_name(read_line("Имя лошади (Enter — «Моя лошадь»): ",
                                          "Моя лошадь"));
    string breed = sanitize_name(read_line("Порода (Enter — «Своя порода»): ",
                                           "Своя порода"));
    int replace_index = -1;
    for (int i = 0; i < (int)horses.size(); ++i) {
        if (horses[(size_t)i].name == name) {
            replace_index = i;
            break;
        }
    }
    if (replace_index >= 0) {
        cout << "Лошадь с именем «" << name
             << "» уже есть. Заменить её? 1 — да, 0 — нет: ";
        if (read_int(0, 1) == 0) {
            cout << "Создание отменено.\n";
            return false;
        }
    }
    vector<Bonus> bonuses = all_bonuses();
    cout << "\nПассивка лошади:\n";
    for (int i = 0; i < (int)bonuses.size(); ++i) {
        cout << "  " << i + 1 << ". " << bonus_name(bonuses[(size_t)i])
             << " — " << bonus_description(bonuses[(size_t)i]) << "\n";
    }
    cout << "  0. Отмена\n";
    cout << "Выберите пассивку: ";
    int bonus_choice = read_int(0, (int)bonuses.size());
    if (bonus_choice == 0) {
        cout << "Создание отменено.\n";
        return false;
    }
    Bonus chosen_bonus = bonuses[(size_t)bonus_choice - 1];
    int stats[3] = {custom_stat_min, custom_stat_min, custom_stat_min};
    int remaining = custom_total_budget - custom_stat_min * 3;
    while (true) {
        cout << "\n--- Распределение очков ---\n";
        cout << "Скорость " << stats[0]
             << " | Выносливость " << stats[1]
             << " | Контроль " << stats[2]
             << " | Осталось очков: " << remaining << "\n";
        cout << "1. +1 к скорости\n";
        cout << "2. +1 к выносливости\n";
        cout << "3. +1 к контролю\n";
        cout << "4. Сбросить распределение\n";
        cout << "5. Распределить случайно\n";
        cout << "6. Готово\n";
        cout << "0. Отмена\n";
        cout << "Выбор: ";
        int choice = read_int(0, 6);
        if (choice == 0) {
            cout << "Создание отменено.\n";
            return false;
        }
        if (choice >= 1 && choice <= 3) {
            int index = choice - 1;
            if (remaining <= 0) {
                cout << "Все очки уже распределены. Нажмите 6, чтобы завершить.\n";
            } else if (stats[index] >= custom_stat_max) {
                cout << "Эта характеристика уже на максимуме ("
                     << custom_stat_max << ").\n";
            } else {
                ++stats[index];
                --remaining;
            }
        } else if (choice == 4) {
            stats[0] = stats[1] = stats[2] = custom_stat_min;
            remaining = custom_total_budget - custom_stat_min * 3;
            cout << "Распределение сброшено.\n";
        } else if (choice == 5) {
            stats[0] = stats[1] = stats[2] = custom_stat_min;
            remaining = custom_total_budget - custom_stat_min * 3;
            while (remaining > 0) {
                vector<int> available;
                for (int i = 0; i < 3; ++i) {
                    if (stats[i] < custom_stat_max) {
                        available.push_back(i);
                    }
                }
                if (available.empty()) {
                    break;
                }
                int index = available[(size_t)random_int(0, (int)available.size() - 1)];
                ++stats[index];
                --remaining;
            }
            cout << "Очки распределены случайно.\n";
        } else if (choice == 6) {
            if (remaining > 0) {
                cout << "Осталось " << remaining
                     << " очков. Завершить и сохранить их нераспределёнными? "
                     << "1 — да, 0 — вернуться: ";
                if (read_int(0, 1) == 0) {
                    continue;
                }
            }
            break;
        }
    }
    CustomHorse created;
    created.name = name;
    created.breed = breed;
    created.stats[0] = stats[0];
    created.stats[1] = stats[1];
    created.stats[2] = stats[2];
    created.bonus_ = chosen_bonus;
    cout << "\nВаша лошадь:\n";
    print_custom_horse_card(created);
    cout << "Сохранить лошадь? 1 — да, 0 — нет: ";
    if (read_int(0, 1) == 0) {
        cout << "Создание отменено.\n";
        return false;
    }
    if (replace_index >= 0) {
        horses[(size_t)replace_index] = created;
    } else {
        horses.push_back(created);
    }
    if (!save_custom_horses(horses)) {
        cout << "Не удалось сохранить лошадь в custom_horses.txt.\n";
        return false;
    }
    cout << "Лошадь «" << created.name
         << "» сохранена. Она появится на выборе в новой игре.\n";
    return true;
}
void delete_custom_horse_interactive() {
    vector<CustomHorse> horses = load_custom_horses();
    if (horses.empty()) {
        cout << "В конструкторе пока нет сохранённых лошадей.\n";
        return;
    }
    cout << "\nВыберите лошадь для удаления:\n";
    for (int i = 0; i < (int)horses.size(); ++i) {
        cout << "  " << i + 1 << ". ";
        print_custom_horse_card(horses[(size_t)i]);
    }
    cout << "  0. Назад\n";
    cout << "Выбор: ";
    int choice = read_int(0, (int)horses.size());
    if (choice == 0) {
        return;
    }
    const CustomHorse& horse = horses[(size_t)choice - 1];
    cout << "Удалить лошадь «" << horse.name << "»? 1 — да, 0 — нет: ";
    if (read_int(0, 1) == 0) {
        return;
    }
    string removed_name = horse.name;
    horses.erase(horses.begin() + (choice - 1));
    if (save_custom_horses(horses)) {
        cout << "Лошадь «" << removed_name << "» удалена.\n";
    } else {
        cout << "Не удалось обновить custom_horses.txt.\n";
    }
}
void horse_constructor_menu() {
    int choice = 1;
    while (choice != 3) {
        cout << "\n========== КОНСТРУКТОР ЛОШАДЕЙ ==========\n";
        vector<CustomHorse> horses = load_custom_horses();
        if (horses.empty()) {
            cout << "Сохранённых лошадей пока нет.\n";
        } else {
            cout << "Ваши лошади:\n";
            for (int i = 0; i < (int)horses.size(); ++i) {
                cout << "  " << i + 1 << ". ";
                print_custom_horse_card(horses[(size_t)i]);
            }
        }
        cout << "1. Создать новую лошадь\n";
        cout << "2. Удалить лошадь\n";
        cout << "3. Назад\n";
        cout << "Выбор: ";
        choice = read_int(1, 3);
        if (choice == 1) {
            create_custom_horse_interactive();
        } else if (choice == 2) {
            delete_custom_horse_interactive();
        }
    }
}
class PlayerProfile {
    public:
        static constexpr int initial_rating = 1000;
        static constexpr int max_rating = 3000;
        PlayerProfile() {
            load();
        }
        int rating() const { return rating_; }
        int best_rating() const { return best_rating_; }
        int races() const { return races_; }
        int wins() const { return wins_; }
        int top3() const { return top3_; }
        int streak() const { return streak_; }
        int best_streak() const { return best_streak_; }
        string title() const { return title_for(rating_); }
        static string title_for(int rating) {
            if (rating >= 1800) return "Легенда";
            if (rating >= 1600) return "Мастер";
            if (rating >= 1400) return "Профессионал";
            if (rating >= 1200) return "Наездник";
            if (rating >= 1000) return "Любитель";
            return "Новичок";
        }
        static int next_threshold(int rating) {
            if (rating < 1000) return 1000;
            if (rating < 1200) return 1200;
            if (rating < 1400) return 1400;
            if (rating < 1600) return 1600;
            if (rating < 1800) return 1800;
            return 0;
        }
        int record_race(int place, int participants, int difficulty) {
            if (place < 1 || participants < 2 || place > participants) {
                return 0;
            }
            int old_rating = rating_;
            double score = (double)(participants - place) / (participants - 1);
            double factor = 0.8 + 0.2 * clamp(difficulty, 1, 3);
            int delta = (int)llround(40.0 * (score - 0.5) * factor);
            rating_ = clamp(rating_ + delta, 0, max_rating);
            ++races_;
            if (place == 1) {
                ++wins_;
                ++streak_;
            } else {
                streak_ = 0;
            }
            if (place <= 3) {
                ++top3_;
            }
            if (streak_ > best_streak_) {
                best_streak_ = streak_;
            }
            if (rating_ > best_rating_) {
                best_rating_ = rating_;
            }
            save();
            return rating_ - old_rating;
        }
        bool save() const {
            ofstream file("rating.txt");
            if (!file) {
                return false;
            }
            file << "version = 1\n";
            file << "rating = " << rating_ << "\n";
            file << "best_rating = " << best_rating_ << "\n";
            file << "races = " << races_ << "\n";
            file << "wins = " << wins_ << "\n";
            file << "top3 = " << top3_ << "\n";
            file << "streak = " << streak_ << "\n";
            file << "best_streak = " << best_streak_ << "\n";
            return static_cast<bool>(file);
        }
    private:
        int rating_ = initial_rating;
        int best_rating_ = initial_rating;
        int races_ = 0;
        int wins_ = 0;
        int top3_ = 0;
        int streak_ = 0;
        int best_streak_ = 0;
        void load() {
            ifstream file("rating.txt");
            string line;
            while (getline(file, line)) {
                size_t equal_pos = line.find('=');
                if (equal_pos == string::npos) {
                    continue;
                }
                string key = trim_copy(line.substr(0, equal_pos));
                string value = trim_copy(line.substr(equal_pos + 1));
                if (key == "rating") {
                    rating_ = clamp(text_to_int(value, initial_rating),
                                    0, max_rating);
                } else if (key == "best_rating") {
                    best_rating_ = clamp(text_to_int(value, initial_rating),
                                         0, max_rating);
                } else if (key == "races") {
                    races_ = max(0, text_to_int(value, 0));
                } else if (key == "wins") {
                    wins_ = max(0, text_to_int(value, 0));
                } else if (key == "top3") {
                    top3_ = max(0, text_to_int(value, 0));
                } else if (key == "streak") {
                    streak_ = max(0, text_to_int(value, 0));
                } else if (key == "best_streak") {
                    best_streak_ = max(0, text_to_int(value, 0));
                }
            }
            wins_ = min(wins_, races_);
            top3_ = clamp(top3_, wins_, races_);
            best_rating_ = max(best_rating_, rating_);
            best_streak_ = max(best_streak_, streak_);
        }
};
void show_player_rating(const PlayerProfile& profile) {
    cout << "\n========== РЕЙТИНГ ИГРОКА ==========\n";
    cout << "Текущий рейтинг: " << profile.rating()
         << " (" << profile.title() << ")\n";
    cout << "Лучший рейтинг: " << profile.best_rating() << "\n";
    cout << "Гонок: " << profile.races()
         << " | Побед: " << profile.wins()
         << " | В тройке: " << profile.top3() << "\n";
    cout << "Серия побед: " << profile.streak()
         << " | Лучшая серия: " << profile.best_streak() << "\n";
    int next = PlayerProfile::next_threshold(profile.rating());
    if (next > 0) {
        cout << "До следующего звания: " << next - profile.rating()
             << " очков (нужно " << next << ").\n";
    } else {
        cout << "Вы достигли высшего звания!\n";
    }
    cout << "\nЗвания:\n";
    cout << "  0..999 — Новичок\n";
    cout << "  1000..1199 — Любитель\n";
    cout << "  1200..1399 — Наездник\n";
    cout << "  1400..1599 — Профессионал\n";
    cout << "  1600..1799 — Мастер\n";
    cout << "  1800+ — Легенда\n";
    cout << "Рейтинг меняется после каждой гонки: чем выше место и\n";
    cout << "сложность, тем больше очков. Рейтинг сохраняется в rating.txt.\n";
}
class Jockey {
    public:
        Jockey() {
        }
        Jockey(const string& name, int skill, int fitness, int intuition)
            : name_(name) {
            stats_[0] = clamp(skill, 1, 20);
            stats_[1] = clamp(fitness, 1, 20);
            stats_[2] = clamp(intuition, 1, 20);
        }
        const string& name() const { return name_; }
        void set_name(const string& name) { name_ = name; }
        int stat(Stat stat) const { return stats_[(int)stat]; }
        void improve(Stat stat, int amount = 1) {
            int& value = stats_[(int)stat];
            value = min(20, value + amount);
        }
        int bonus(Stat kind) const { return stat(kind) / 3; }
        int level() const { return level_; }
        int xp() const { return xp_; }
        int xp_to_next() const { return 50 + (level_ - 1) * 35; }
        int add_xp(int amount) {
            if (amount <= 0) {
                return 0;
            }
            int levels = 0;
            xp_ += amount;
            while (xp_ >= xp_to_next()) {
                xp_ -= xp_to_next();
                ++level_;
                int index = random_int(0, 2);
                if (stats_[index] < 20) {
                    ++stats_[index];
                }
                ++levels;
            }
            return levels;
        }
        int money() const { return money_; }
        void add_money(int amount) { money_ = max(0, money_ + amount); }
        bool spend_money(int amount) {
            if (money_ < amount) {
                return false;
            }
            money_ -= amount;
            return true;
        }
        string title() const {
            if (level_ >= 7) return "Мастер";
            if (level_ >= 5) return "Опытный жокей";
            if (level_ >= 3) return "Наездник";
            return "Новичок";
        }
        void load_state(int level, int xp, int money) {
            level_ = clamp(level, 1, 99);
            xp_ = max(0, xp);
            money_ = max(0, money);
        }
    private:
        string name_ = "Алекс";
        int stats_[3] = {4, 4, 4};
        int level_ = 1;
        int xp_ = 0;
        int money_ = 500;
};
class Race {
    public:
        Race(Horse& horse, Jockey& jockey, int difficulty, int segments,
             const string& difficulty_name);
        int run();
        int participants() const { return (int)entries_.size(); }
    private:
        struct Entry {
            Horse* horse;
            int progress;
            bool player;
        };
        struct CheckResult {
            int natural;
            int total;
            int dc;
            bool success;
            bool crit;
            bool rerolled;
        };
        Horse& player_;
        Jockey& jockey_;
        int difficulty_;
        int segments_;
        string difficulty_name_;
        vector<Horse> rivals_;
        vector<Entry> entries_;
        int player_index_ = 0;
        int position_of(const Entry& entry) const;
        int player_position() const;
        void show_standings() const;
        int rival_gain(Entry& entry, int segment);
        CheckResult roll_check(Stat stat, int dc, int segment, int position);
        CheckResult make_check(Stat stat, int dc, int segment, int position);
};
Race::Race(Horse& horse, Jockey& jockey, int difficulty, int segments,
           const string& difficulty_name)
    : player_(horse), jockey_(jockey),
      difficulty_(clamp(difficulty, 1, 3)),
      segments_(clamp(segments, 3, 12)),
      difficulty_name_(difficulty_name) {
    vector<string> names = {
        "Буран", "Ласточка", "Гром", "Заря", "Сокол",
        "Искра", "Тайфун", "Метель", "Пегас", "Вихрь"
    };
    vector<string> breeds = {
        "Орловский рысак", "Арабская чистокровная", "Ахалтекинец",
        "Владимирский тяжеловоз", "Донская порода", "Тракененская"
    };
    names.erase(remove(names.begin(), names.end(), player_.name()), names.end());
    shuffle(names.begin(), names.end(), rng());
    shuffle(breeds.begin(), breeds.end(), rng());
    vector<Bonus> bonuses = all_bonuses();
    bonuses.erase(remove(bonuses.begin(), bonuses.end(), player_.bonus()), bonuses.end());
    shuffle(bonuses.begin(), bonuses.end(), rng());
    rivals_.reserve(3);
    for (int i = 0; i < 3; ++i) {
        int target = player_.total() + difficulty_ - 2 + random_int(-1, 2);
        target = clamp(target, 9, 45);
        Horse rival = Horse::make_rival(names[(size_t)i % names.size()],
                                        breeds[(size_t)i % breeds.size()],
                                        target,
                                        bonuses[(size_t)i % bonuses.size()]);
        rivals_.push_back(rival);
    }
    for (Horse& rival : rivals_) {
        entries_.push_back({&rival, 0, false});
    }
    entries_.push_back({&player_, 0, true});
    player_index_ = (int)entries_.size() - 1;
}
int Race::position_of(const Entry& entry) const {
    int place = 1;
    for (const Entry& other : entries_) {
        if (&other != &entry && other.progress > entry.progress) {
            ++place;
        }
    }
    return place;
}
int Race::player_position() const {
    return position_of(entries_[player_index_]);
}
void Race::show_standings() const {
    vector<int> order(entries_.size());
    for (int i = 0; i < (int)order.size(); ++i) {
        order[i] = i;
    }
    sort(order.begin(), order.end(), [&](int a, int b) {
        return entries_[a].progress > entries_[b].progress;
    });
    cout << "  Положение:";
    for (int index : order) {
        const Entry& entry = entries_[index];
        cout << " " << position_of(entry) << ") "
             << (entry.player ? "ВЫ" : entry.horse->name())
             << " " << entry.progress << ";";
    }
    cout << "\n";
}
int Race::rival_gain(Entry& entry, int segment) {
    int position = position_of(entry);
    int power = entry.horse->total();
    int gain = 2 + power / 10 + random_int(0, 4);
    gain += entry.horse->passive_flat(entry.horse->best_stat(), segment,
                                      segments_, position);
    return max(1, gain);
}
Race::CheckResult Race::roll_check(Stat stat, int dc, int segment, int position) {
    int natural = random_int(1, 20);
    int horse_stat = player_.stat(stat);
    int jockey_bonus = jockey_.bonus(stat);
    bool sensitive = player_.bonus() == Bonus::Sensitive && stat == Stat::Control;
    if (sensitive) {
        jockey_bonus *= 2;
    }
    int passive = player_.passive_flat(stat, segment, segments_, position);
    int condition = player_.condition_modifier();
    int total = natural + horse_stat + jockey_bonus + passive + condition;
    bool crit = natural == 20 ||
                (player_.bonus() == Bonus::Lucky && natural == 19);
    bool success = crit || (natural != 1 && total >= dc);
    cout << "  Бросок d20: " << natural;
    cout << " + " << horse_stat << " (" << stat_name(stat) << ")";
    if (jockey_bonus != 0) {
        cout << " + " << jockey_bonus << " (жокей";
        if (sensitive) {
            cout << ", x2";
        }
        cout << ")";
    }
    if (passive != 0) {
        cout << " + " << passive << " («" << player_.bonus_name_text() << "»)";
    }
    if (condition != 0) {
        cout << (condition > 0 ? " + " : " - ") << abs(condition)
             << " (состояние)";
    }
    cout << " = " << total << " против " << dc << " — ";
    if (crit) {
        cout << "критический успех!\n";
    } else if (natural == 1) {
        cout << "провал (единица)!\n";
    } else if (success) {
        cout << "успех!\n";
    } else {
        cout << "провал.\n";
    }
    CheckResult result;
    result.natural = natural;
    result.total = total;
    result.dc = dc;
    result.success = success;
    result.crit = crit;
    result.rerolled = false;
    return result;
}
Race::CheckResult Race::make_check(Stat stat, int dc, int segment, int position) {
    CheckResult result = roll_check(stat, dc, segment, position);
    if (!result.success && player_.reroll_available()) {
        cout << "  Пассивка «Упрямец»: перебросить проверку? 1 — да, 0 — нет: ";
        if (read_int(0, 1) == 1) {
            player_.use_reroll();
            cout << "  Переброс:\n";
            result = roll_check(stat, dc, segment, position);
            result.rerolled = true;
        }
    }
    return result;
}
int Race::run() {
    cout << "\n========== ГОНКА ==========\n";
    cout << "Дистанция: " << segments_ << " " << segments_word(segments_)
         << ". Сложность: " << difficulty_name_ << ".\n";
    cout << "Соперники:\n";
    for (const Horse& rival : rivals_) {
        cout << "  - " << rival.name() << " (" << rival.breed()
             << "), пассивка «" << rival.bonus_name_text() << "»\n";
    }
    cout << "Ваша лошадь: " << player_.name() << " (" << player_.breed()
         << "), пассивка «" << player_.bonus_name_text() << "»\n";
    cout << "Статы: скорость " << player_.stat(Stat::Speed)
         << " | выносливость " << player_.stat(Stat::Stamina)
         << " | контроль " << player_.stat(Stat::Control) << "\n";
    cout << "1 — начать заезд, 0 — отказаться: ";
    if (read_int(0, 1) == 0) {
        cout << "Вы отказались от гонки.\n";
        return 0;
    }
    player_.prepare_for_race();
    for (int segment = 0; segment < segments_; ++segment) {
        int position = player_position();
        cout << "\n--- Отрезок " << segment + 1 << "/" << segments_
             << " | позиция " << position << "/" << entries_.size()
             << " | энергия " << player_.energy() << "/" << player_.max_energy()
             << " ---\n";
        cout << "Выберите тактику:\n";
        cout << "  1. Ускориться — проверка скорости, при успехе +2 к продвижению (энергия "
             << player_.race_energy_cost(Stat::Speed) << ")\n";
        cout << "  2. Держать темп — проверка выносливости (энергия "
             << player_.race_energy_cost(Stat::Stamina) << ")\n";
        cout << "  3. Аккуратно — проверка контроля, сложность ниже, но продвижение меньше (энергия "
             << player_.race_energy_cost(Stat::Control) << ")\n";
        int choice = read_int(1, 3);
        Stat stat = Stat::Stamina;
        int dc_mod = 0;
        int success_bonus = 0;
        int failure_gain = 1;
        if (choice == 1) {
            stat = Stat::Speed;
            dc_mod = 1;
            success_bonus = 2;
        } else if (choice == 2) {
            stat = Stat::Stamina;
        } else {
            stat = Stat::Control;
            dc_mod = -1;
            success_bonus = -1;
            failure_gain = 3;
        }
        int dc = 10 + difficulty_ + segment / 2 + dc_mod;
        CheckResult result = make_check(stat, dc, segment, position);
        int energy_cost = player_.race_energy_cost(stat);
        player_.change_energy(-energy_cost);
        int gain = 0;
        if (result.success) {
            int margin = max(0, result.total - result.dc);
            gain = 6 + min(6, margin / 2) + random_int(0, 2) + success_bonus;
            if (result.crit) {
                gain += 4;
            }
        } else {
            gain = failure_gain + random_int(0, 2);
            player_.change_mood(-4);
            player_.change_health(-1);
        }
        gain = max(1, gain);
        entries_[player_index_].progress += gain;
        cout << "  Продвижение: +" << gain
             << ". Энергия: " << player_.energy() << "/"
             << player_.max_energy() << ".\n";
        vector<int> rival_gains;
        for (Entry& entry : entries_) {
            if (!entry.player) {
                rival_gains.push_back(rival_gain(entry, segment));
            }
        }
        cout << "  Соперники:";
        int rival_index = 0;
        for (Entry& entry : entries_) {
            if (entry.player) {
                continue;
            }
            entry.progress += rival_gains[(size_t)rival_index];
            cout << " " << entry.horse->name() << " +"
                 << rival_gains[(size_t)rival_index] << ";";
            ++rival_index;
        }
        cout << "\n";
        show_standings();
    }
    int place = player_position();
    cout << "\n========== ФИНИШ ==========\n";
    cout << "Вы заняли " << place << "-е место!\n";
    static const int prize_factors[4] = {10, 6, 4, 2};
    int factor = prize_factors[clamp(place, 1, 4) - 1];
    int prize = (60 + segments_ * 18) * difficulty_ * factor / 10;
    jockey_.add_money(prize);
    int xp = 30 + segments_ * 3 + (4 - place) * 8;
    int horse_levels = player_.add_xp(xp);
    int jockey_levels = jockey_.add_xp(xp);
    player_.note_race(place);
    cout << "Приз: " << prize << " монет. Опыт лошади: +" << xp
         << ", опыт жокея: +" << xp << ".\n";
    if (horse_levels > 0) {
        cout << "Лошадь повысила уровень до " << player_.level() << "!\n";
    }
    if (jockey_levels > 0) {
        cout << "Жокей повысил уровень до " << jockey_.level() << "!\n";
    }
    cout << "Энергия лошади: " << player_.energy() << "/"
         << player_.max_energy() << ". Настроение: " << player_.mood()
         << ". Здоровье: " << player_.health() << ".\n";
    return place;
}
class Game {
    public:
        Game(Settings& settings, PlayerProfile& profile)
            : settings_(settings), profile_(profile) {
        }
        void new_game();
        bool load_interactive();
        void run();
    private:
        Settings& settings_;
        PlayerProfile& profile_;
        Jockey jockey_;
        vector<Horse> horses_;
        int active_ = 0;
        filesystem::path current_save_path_;
        string current_save_name_;
        Horse& active_horse() { return horses_[active_]; }
        const Horse& active_horse() const { return horses_[active_]; }
        int difficulty() const { return settings_.difficulty_index(); }
        int race_segments() const {
            return clamp(settings_.duration() / 5, 3, 12);
        }
        string default_save_name() const;
        string unique_save_name(const string& base) const;
        bool save_to_path(const filesystem::path& path, const string& name) const;
        void save_game();
        bool quick_save();
        bool load_from_path(const filesystem::path& path, const string& name);
        void show_header();
        void show_horses();
        void train_horse();
        void care_horse();
        void train_jockey();
        void start_race();
        void buy_horse();
};
void Game::show_header() {
    cout << "\n========================================\n";
    cout << " Конюшня | " << jockey_.name() << " — " << jockey_.title()
         << " (ур. " << jockey_.level() << ")\n";
    cout << " Монеты: " << jockey_.money()
         << " | Сложность: " << settings_.difficulty_name()
         << " | Гонка: " << race_segments() << " "
         << segments_word(race_segments()) << "\n";
    cout << " Рейтинг игрока: " << profile_.rating()
         << " (" << profile_.title() << ")\n";
    if (!current_save_name_.empty()) {
        cout << " Сохранение: " << current_save_name_ << "\n";
    }
    if (!horses_.empty()) {
        const Horse& horse = active_horse();
        cout << " Лошадь: " << horse.name() << " (ур. " << horse.level() << ")"
             << " | Энергия " << horse.energy() << "/" << horse.max_energy()
             << " | Настроение " << horse.mood()
             << " | Здоровье " << horse.health() << "\n";
    }
    cout << "========================================\n";
}
void Game::new_game() {
    cout << "\n========== НОВАЯ ИГРА ==========\n";
    cout << "Добро пожаловать на конюшню! Здесь вы растите жокея\n";
    cout << "и его лошадей: тренируйте их, заботьтесь и побеждайте в гонках.\n\n";
    string jockey_name = read_line("Имя жокея (Enter — Алекс): ");
    if (jockey_name.empty()) {
        jockey_name = "Алекс";
    }
    jockey_ = Jockey(sanitize_name(jockey_name), 4, 4, 4);
    horses_.clear();
    active_ = 0;
    current_save_path_.clear();
    current_save_name_.clear();
    vector<string> names = {
        "Буран", "Ласточка", "Гром", "Заря", "Сокол",
        "Искра", "Тайфун", "Метель", "Пегас", "Вихрь"
    };
    vector<string> breeds = {
        "Орловский рысак", "Арабская чистокровная", "Ахалтекинец",
        "Владимирский тяжеловоз", "Донская порода", "Тракененская"
    };
    vector<Horse> candidates;
    vector<bool> from_constructor;
    auto rebuild_candidates = [&]() {
        candidates.clear();
        from_constructor.clear();
        vector<CustomHorse> custom = load_custom_horses();
        for (const CustomHorse& horse : custom) {
            candidates.push_back(custom_to_horse(horse));
            from_constructor.push_back(true);
        }
        vector<string> available_names = names;
        for (const CustomHorse& horse : custom) {
            available_names.erase(
                remove(available_names.begin(), available_names.end(), horse.name),
                available_names.end());
        }
        vector<string> available_breeds = breeds;
        vector<Bonus> bonuses = all_bonuses();
        for (const CustomHorse& horse : custom) {
            bonuses.erase(remove(bonuses.begin(), bonuses.end(), horse.bonus_),
                          bonuses.end());
        }
        if (bonuses.empty()) {
            bonuses = all_bonuses();
        }
        shuffle(available_names.begin(), available_names.end(), rng());
        shuffle(available_breeds.begin(), available_breeds.end(), rng());
        shuffle(bonuses.begin(), bonuses.end(), rng());
        for (int i = 0; i < 3; ++i) {
            string candidate_name = i < (int)available_names.size()
                ? available_names[(size_t)i]
                : "Претендент " + to_string(i + 1);
            string candidate_breed =
                available_breeds[(size_t)i % available_breeds.size()];
            candidates.push_back(Horse::make_candidate(
                candidate_name, candidate_breed, bonuses[(size_t)i]));
            from_constructor.push_back(false);
        }
    };
    rebuild_candidates();
    int choice = 0;
    while (true) {
        cout << "Выберите первую лошадь:\n";
        for (int i = 0; i < (int)candidates.size(); ++i) {
            cout << "\n" << i + 1 << ". ";
            if (from_constructor[(size_t)i]) {
                cout << "[Ваша лошадь из конструктора] ";
            }
            print_horse_card(candidates[(size_t)i]);
        }
        cout << "\n0. Создать свою лошадь в конструкторе\n";
        cout << "Ваш выбор: ";
        choice = read_int(0, (int)candidates.size());
        if (choice == 0) {
            create_custom_horse_interactive();
            rebuild_candidates();
            continue;
        }
        break;
    }
    Horse chosen = candidates[(size_t)choice - 1];
    string custom_name = read_line(
        "Имя лошади (Enter — оставить «" + chosen.name() + "»): ");
    if (!custom_name.empty()) {
        chosen.set_name(sanitize_name(custom_name));
    }
    horses_.push_back(chosen);
    cout << "\nОтлично! У вас " << jockey_.money() << " монет.\n";
    cout << "Тренируйте лошадь, заботьтесь о ней и выходите на гонки.\n";
    cout << "Помните: у каждой лошади есть уникальная пассивка — она\n";
    cout << "срабатывает во время гонки.\n";
}
void Game::show_horses() {
    if (horses_.empty()) {
        cout << "У вас пока нет лошадей.\n";
        return;
    }
    cout << "\n--- Мои лошади ---\n";
    for (int i = 0; i < (int)horses_.size(); ++i) {
        cout << (i == active_ ? "-> " : "   ") << i + 1 << ". ";
        print_horse_card(horses_[(size_t)i]);
        if (i + 1 < (int)horses_.size()) {
            cout << "\n";
        }
    }
    cout << "\nВыберите лошадь для выступлений (0 — назад): ";
    int choice = read_int(0, (int)horses_.size());
    if (choice > 0) {
        active_ = choice - 1;
        cout << "Активная лошадь: " << active_horse().name() << ".\n";
    }
}
void Game::train_horse() {
    Horse& horse = active_horse();
    cout << "\n--- Тренировка: " << horse.name() << " ---\n";
    cout << "Энергия " << horse.energy() << "/" << horse.max_energy()
         << " | Настроение " << horse.mood()
         << " | Монеты " << jockey_.money() << "\n";
    cout << "1. " << stat_title(Stat::Speed) << " (" << horse.stat(Stat::Speed) << ")\n";
    cout << "2. " << stat_title(Stat::Stamina) << " (" << horse.stat(Stat::Stamina) << ")\n";
    cout << "3. " << stat_title(Stat::Control) << " (" << horse.stat(Stat::Control) << ")\n";
    cout << "4. Назад\n";
    cout << "Выбор: ";
    int choice = read_int(1, 4);
    if (choice == 4) {
        return;
    }
    Stat stat = static_cast<Stat>(choice - 1);
    if (horse.stat(stat) >= 20) {
        cout << stat_title(stat) << " уже на максимуме (20).\n";
        return;
    }
    if (horse.energy() < 25) {
        cout << "Лошадь слишком устала для тренировки. Нужен отдых.\n";
        return;
    }
    if (!jockey_.spend_money(40)) {
        cout << "Не хватает монет: тренировка стоит 40.\n";
        return;
    }
    horse.change_energy(-25);
    horse.change_mood(-5);
    int success_chance = clamp(55 + (horse.mood() - 50) / 2 +
                               (jockey_.level() - 1) * 3, 25, 90);
    bool success = chance(success_chance);
    int xp = success ? 20 : 10;
    int levels = horse.add_xp(xp);
    if (success) {
        horse.improve(stat);
        cout << "Успех! " << stat_title(stat) << " +1 (теперь "
             << horse.stat(stat) << ").\n";
    } else {
        horse.change_mood(-3);
        cout << "Тренировка не удалась, но лошадь получила опыт.\n";
    }
    cout << "Опыт лошади: +" << xp << " ("
         << horse.xp() << "/" << horse.xp_to_next() << ").\n";
    if (levels > 0) {
        cout << "Лошадь повысила уровень до " << horse.level() << "!\n";
    }
}
void Game::care_horse() {
    Horse& horse = active_horse();
    cout << "\n--- Забота: " << horse.name() << " ---\n";
    cout << "Энергия " << horse.energy() << "/" << horse.max_energy()
         << " | Настроение " << horse.mood()
         << " | Здоровье " << horse.health()
         << " | Монеты " << jockey_.money() << "\n";
    cout << "1. Покормить (30 монет): +20 энергии, +8 настроения, +3 здоровья\n";
    cout << "2. Почистить (бесплатно): +12 настроения, +2 здоровья\n";
    cout << "3. Погулять (бесплатно): +10 настроения, +5 энергии\n";
    cout << "4. Отдых (бесплатно): +35 энергии, +5 здоровья\n";
    cout << "5. Назад\n";
    cout << "Выбор: ";
    int choice = read_int(1, 5);
    if (choice == 5) {
        return;
    }
    int xp = 5;
    switch (choice) {
        case 1:
            if (!jockey_.spend_money(30)) {
                cout << "Не хватает монет: кормление стоит 30.\n";
                return;
            }
            horse.change_energy(20);
            horse.change_mood(8);
            horse.change_health(3);
            cout << "Лошадь с аппетитом всё съела.\n";
            break;
        case 2:
            horse.change_mood(12);
            horse.change_health(2);
            xp = 4;
            cout << "Лошадь довольно фыркает после чистки.\n";
            break;
        case 3:
            horse.change_mood(10);
            horse.change_energy(5);
            xp = 4;
            cout << "Прогулка подняла настроение.\n";
            break;
        case 4:
            horse.change_energy(35);
            horse.change_health(5);
            horse.change_mood(2);
            xp = 3;
            cout << "Лошадь хорошо отдохнула.\n";
            break;
        default:
            return;
    }
    int levels = horse.add_xp(xp);
    int jockey_levels = jockey_.add_xp(2);
    cout << "Энергия: " << horse.energy() << "/" << horse.max_energy()
         << ", настроение: " << horse.mood()
         << ", здоровье: " << horse.health() << ".\n";
    if (levels > 0) {
        cout << "Лошадь повысила уровень до " << horse.level() << "!\n";
    }
    if (jockey_levels > 0) {
        cout << "Жокей повысил уровень до " << jockey_.level() << "!\n";
    }
}
void Game::train_jockey() {
    cout << "\n--- Тренировка жокея ---\n";
    cout << jockey_.name() << " — " << jockey_.title()
         << ", уровень " << jockey_.level()
         << " (опыт " << jockey_.xp() << "/" << jockey_.xp_to_next() << ")\n";
    cout << "Мастерство " << jockey_.stat(Stat::Control)
         << " | Физподготовка " << jockey_.stat(Stat::Stamina)
         << " | Чутьё " << jockey_.stat(Stat::Speed) << "\n";
    cout << "Монеты: " << jockey_.money() << "\n";
    cout << "1. Мастерство (" << jockey_.stat(Stat::Control) << ")\n";
    cout << "2. Физподготовка (" << jockey_.stat(Stat::Stamina) << ")\n";
    cout << "3. Чутьё (" << jockey_.stat(Stat::Speed) << ")\n";
    cout << "4. Назад\n";
    cout << "Выбор: ";
    int choice = read_int(1, 4);
    if (choice == 4) {
        return;
    }
    Stat stat = jockey_training_stat(choice);
    static const char* jockey_stat_names[3] = {
        "Мастерство", "Физподготовка", "Чутьё"
    };
    const char* jockey_stat_name = jockey_stat_names[choice - 1];
    if (jockey_.stat(stat) >= 20) {
        cout << jockey_stat_name << " уже на максимуме (20).\n";
        return;
    }
    if (!jockey_.spend_money(80)) {
        cout << "Не хватает монет: тренировка жокея стоит 80.\n";
        return;
    }
    int success_chance = clamp(55 + (jockey_.level() - 1) * 3, 25, 90);
    bool success = chance(success_chance);
    int xp = success ? 25 : 10;
    int levels = jockey_.add_xp(xp);
    if (success) {
        jockey_.improve(stat);
        cout << "Успех! " << jockey_stat_name << " +1 (теперь "
             << jockey_.stat(stat) << ").\n";
    } else {
        cout << "Тренировка не удалась, но опыт получен.\n";
    }
    cout << "Опыт жокея: +" << xp << " ("
         << jockey_.xp() << "/" << jockey_.xp_to_next() << ").\n";
    if (levels > 0) {
        cout << "Жокей повысил уровень до " << jockey_.level() << "!\n";
    }
}
void Game::start_race() {
    Horse& horse = active_horse();
    if (horse.energy() < 20) {
        cout << "Лошадь слишком устала для гонки (энергия "
             << horse.energy() << "). Дайте ей отдохнуть.\n";
        return;
    }
    Race race(horse, jockey_, difficulty(), race_segments(),
              settings_.difficulty_name());
    int place = race.run();
    if (place > 0) {
        int best_before = profile_.best_rating();
        int rating_delta =
            profile_.record_race(place, race.participants(), difficulty());
        cout << "Рейтинг игрока: " << profile_.rating()
             << " (" << profile_.title() << ")";
        if (rating_delta != 0) {
            cout << ", " << (rating_delta > 0 ? "+" : "") << rating_delta;
        }
        cout << ".\n";
        if (profile_.rating() > best_before) {
            cout << "Это ваш лучший рейтинг!\n";
        }
        if (quick_save()) {
            cout << "Прогресс сохранён в «" << current_save_name_ << "».\n";
        } else {
            cout << "Не удалось автоматически сохранить прогресс.\n";
        }
    }
}
void Game::buy_horse() {
    if ((int)horses_.size() >= 3) {
        cout << "В конюшне нет места: максимум 3 лошади.\n";
        return;
    }
    vector<string> names = {
        "Буран", "Ласточка", "Гром", "Заря", "Сокол",
        "Искра", "Тайфун", "Метель", "Пегас", "Вихрь"
    };
    vector<string> breeds = {
        "Орловский рысак", "Арабская чистокровная", "Ахалтекинец",
        "Владимирский тяжеловоз", "Донская порода", "Тракененская"
    };
    for (const Horse& horse : horses_) {
        names.erase(remove(names.begin(), names.end(), horse.name()), names.end());
    }
    shuffle(names.begin(), names.end(), rng());
    shuffle(breeds.begin(), breeds.end(), rng());
    if (names.empty()) {
        names.push_back("Новичок");
    }
    int total = active_horse().total() + random_int(-2, 4);
    total = clamp(total, 9, 45);
    vector<Bonus> free_bonuses = all_bonuses();
    for (const Horse& horse : horses_) {
        free_bonuses.erase(remove(free_bonuses.begin(), free_bonuses.end(),
                                  horse.bonus()),
                           free_bonuses.end());
    }
    if (free_bonuses.empty()) {
        free_bonuses = all_bonuses();
    }
    Bonus bonus = free_bonuses[random_int(0, (int)free_bonuses.size() - 1)];
    Horse candidate = Horse::make_rival(names[0], breeds[0], total, bonus);
    int price = 200 + candidate.total() * 12;
    cout << "\n--- Ярмарка ---\n";
    cout << "Предлагается лошадь:\n";
    print_horse_card(candidate);
    cout << "Цена: " << price << " монет. Купить? 1 — да, 0 — нет: ";
    if (read_int(0, 1) == 0) {
        cout << "Вы отказались от покупки.\n";
        return;
    }
    if (!jockey_.spend_money(price)) {
        cout << "Не хватает монет.\n";
        return;
    }
    horses_.push_back(candidate);
    active_ = (int)horses_.size() - 1;
    cout << "Лошадь куплена! Теперь она активна.\n";
}
string Game::default_save_name() const {
    if (!horses_.empty()) {
        return jockey_.name() + " — " + active_horse().name();
    }
    return jockey_.name();
}
string Game::unique_save_name(const string& base) const {
    vector<SaveEntry> saves = scan_saves();
    auto exists = [&saves](const string& candidate) {
        for (const SaveEntry& entry : saves) {
            if (entry.name == candidate) {
                return true;
            }
        }
        return false;
    };
    if (!exists(base)) {
        return base;
    }
    for (int i = 2; i <= 9999; ++i) {
        string candidate = base + " (" + to_string(i) + ")";
        if (!exists(candidate)) {
            return candidate;
        }
    }
    return base + " " +
           to_string(chrono::system_clock::now().time_since_epoch().count());
}
bool Game::save_to_path(const filesystem::path& path, const string& name) const {
    error_code ec;
    if (!path.parent_path().empty()) {
        filesystem::create_directories(path.parent_path(), ec);
    }
    ofstream file(path.string());
    if (!file) {
        return false;
    }
    file << "version = 2\n";
    file << "name = " << name << "\n";
    file << "jockey = " << jockey_.name() << "|"
         << jockey_.stat(Stat::Speed) << "|"
         << jockey_.stat(Stat::Stamina) << "|"
         << jockey_.stat(Stat::Control) << "|"
         << jockey_.level() << "|"
         << jockey_.xp() << "|"
         << jockey_.money() << "\n";
    file << "active = " << active_ << "\n";
    for (const Horse& horse : horses_) {
        file << "horse = " << horse.name() << "|"
             << horse.breed() << "|"
             << horse.stat(Stat::Speed) << "|"
             << horse.stat(Stat::Stamina) << "|"
             << horse.stat(Stat::Control) << "|"
             << horse.level() << "|"
             << horse.xp() << "|"
             << horse.energy() << "|"
             << horse.max_energy() << "|"
             << horse.mood() << "|"
             << horse.health() << "|"
             << static_cast<int>(horse.bonus()) << "|"
             << horse.wins() << "|"
             << horse.races() << "\n";
    }
    return static_cast<bool>(file);
}
void Game::save_game() {
    string default_name =
        current_save_name_.empty() ? default_save_name() : current_save_name_;
    string input =
        read_line("Название сохранения (Enter — «" + default_name + "»): ");
    string name = clean_save_name(input.empty() ? default_name : input);
    vector<SaveEntry> saves = scan_saves();
    for (const SaveEntry& entry : saves) {
        if (entry.name != name) {
            continue;
        }
        cout << "Сохранение «" << name
             << "» уже существует. Перезаписать? 1 — да, 0 — нет: ";
        if (read_int(0, 1) == 0) {
            return;
        }
        if (save_to_path(entry.path, name)) {
            current_save_path_ = entry.path;
            current_save_name_ = name;
            cout << "Сохранение «" << name << "» перезаписано.\n";
        } else {
            cout << "Не удалось сохранить игру.\n";
        }
        return;
    }
    filesystem::path path = new_save_path();
    if (save_to_path(path, name)) {
        current_save_path_ = path;
        current_save_name_ = name;
        cout << "Игра сохранена как «" << name << "».\n";
    } else {
        cout << "Не удалось сохранить игру.\n";
    }
}
bool Game::quick_save() {
    if (!current_save_path_.empty()) {
        return save_to_path(current_save_path_, current_save_name_);
    }
    string name = unique_save_name(default_save_name());
    filesystem::path path = new_save_path();
    if (!save_to_path(path, name)) {
        return false;
    }
    current_save_path_ = path;
    current_save_name_ = name;
    return true;
}
bool Game::load_from_path(const filesystem::path& path, const string& name) {
    ifstream file(path.string());
    if (!file) {
        cout << "Сохранение не найдено.\n";
        return false;
    }
    Jockey loaded_jockey;
    vector<Horse> loaded_horses;
    int loaded_active = 0;
    bool jockey_read = false;
    string line;
    while (getline(file, line)) {
        line = trim_copy(line);
        if (line.empty()) {
            continue;
        }
        size_t equal_pos = line.find('=');
        if (equal_pos == string::npos) {
            continue;
        }
        string key = trim_copy(line.substr(0, equal_pos));
        string value = trim_copy(line.substr(equal_pos + 1));
        if (key == "jockey") {
            vector<string> parts = split_text(value, '|');
            if (parts.size() != 7) {
                cout << "Ошибка сохранения: неверная запись жокея.\n";
                return false;
            }
            int skill = text_to_int(parts[1], -1);
            int fitness = text_to_int(parts[2], -1);
            int intuition = text_to_int(parts[3], -1);
            int level = text_to_int(parts[4], -1);
            int xp = text_to_int(parts[5], -1);
            int money = text_to_int(parts[6], -1);
            if (skill < 1 || skill > 20 || fitness < 1 || fitness > 20 ||
                intuition < 1 || intuition > 20 || level < 1 || level > 99 ||
                xp < 0 || money < 0) {
                cout << "Ошибка сохранения: неверные характеристики жокея.\n";
                return false;
            }
            loaded_jockey = Jockey(parts[0], skill, fitness, intuition);
            loaded_jockey.load_state(level, xp, money);
            jockey_read = true;
        } else if (key == "horse") {
            vector<string> parts = split_text(value, '|');
            if (parts.size() != 14) {
                cout << "Ошибка сохранения: неверная запись лошади.\n";
                return false;
            }
            int speed = text_to_int(parts[2], -1);
            int stamina = text_to_int(parts[3], -1);
            int control = text_to_int(parts[4], -1);
            int level = text_to_int(parts[5], -1);
            int xp = text_to_int(parts[6], -1);
            int energy = text_to_int(parts[7], -1);
            int max_energy = text_to_int(parts[8], -1);
            int mood = text_to_int(parts[9], -1);
            int health = text_to_int(parts[10], -1);
            int bonus = text_to_int(parts[11], -1);
            int wins = text_to_int(parts[12], -1);
            int races = text_to_int(parts[13], -1);
            if (speed < 1 || speed > 20 || stamina < 1 || stamina > 20 ||
                control < 1 || control > 20 || level < 1 || level > 99 ||
                xp < 0 || energy < 0 || max_energy < 50 || max_energy > 400 ||
                energy > max_energy || mood < 0 || mood > 100 ||
                health < 0 || health > 100 || bonus < 0 || bonus > 7 ||
                wins < 0 || races < 0 || wins > races) {
                cout << "Ошибка сохранения: неверные данные лошади.\n";
                return false;
            }
            string horse_name = parts[0].empty() ? "Без имени" : parts[0];
            string breed = parts[1].empty() ? "Неизвестная порода" : parts[1];
            Horse horse(horse_name, breed, static_cast<Bonus>(bonus),
                        speed, stamina, control);
            horse.load_state(level, xp, energy, max_energy,
                             mood, health, wins, races);
            loaded_horses.push_back(horse);
        } else if (key == "active") {
            loaded_active = text_to_int(value, 0);
        }
    }
    if (!jockey_read || loaded_horses.empty()) {
        cout << "Ошибка сохранения: нет данных жокея или лошадей.\n";
        return false;
    }
    if (loaded_active < 0 || loaded_active >= (int)loaded_horses.size()) {
        loaded_active = 0;
    }
    jockey_ = loaded_jockey;
    horses_ = loaded_horses;
    active_ = loaded_active;
    current_save_path_ = path;
    current_save_name_ = name;
    cout << "Игра загружена: «" << name << "».\n";
    return true;
}
bool Game::load_interactive() {
    vector<SaveEntry> saves = scan_saves();
    if (saves.empty()) {
        cout << "Сохранений пока нет.\n";
        return false;
    }
    cout << "\n--- Загрузка игры ---\n";
    print_save_list(saves);
    cout << "Выберите сохранение (0 — назад): ";
    int choice = read_int(0, (int)saves.size());
    if (choice == 0) {
        return false;
    }
    const SaveEntry& entry = saves[(size_t)choice - 1];
    return load_from_path(entry.path, entry.name);
}
void Game::run() {
    int choice = stable_horses;
    while (choice != stable_exit) {
        show_header();
        cout << "1. Мои лошади\n";
        cout << "2. Тренировка лошади\n";
        cout << "3. Забота о лошади\n";
        cout << "4. Тренировка жокея\n";
        cout << "5. Гонка\n";
        cout << "6. Купить лошадь\n";
        cout << "7. Сохранить игру\n";
        cout << "8. В главное меню\n";
        cout << "Выбор: ";
        choice = read_int(stable_horses, stable_exit);
        switch (choice) {
            case stable_horses: {
                show_horses();
                break;
            }
            case stable_train: {
                train_horse();
                break;
            }
            case stable_care: {
                care_horse();
                break;
            }
            case stable_jockey: {
                train_jockey();
                break;
            }
            case stable_race: {
                start_race();
                break;
            }
            case stable_buy: {
                buy_horse();
                break;
            }
            case stable_save: {
                save_game();
                break;
            }
            case stable_exit: {
                break;
            }
            default: {
                break;
            }
        }
    }
    if (!current_save_path_.empty()) {
        if (quick_save()) {
            cout << "Игра сохранена в «" << current_save_name_ << "».\n";
        } else {
            cout << "Не удалось сохранить игру.\n";
        }
    } else {
        cout << "\nСохранить игру перед выходом? 1 — да, 0 — нет: ";
        if (read_int(0, 1) == 1) {
            save_game();
        }
    }
}
void show_settings(Settings& s) {
    int choice = set_difficulty;
    while (choice != set_back) {
        cout << "\nНастройки\n";
        cout << "1. Сложность (сейчас: " << s.difficulty_name() << ")\n";
        cout << "2. Продолжительность (сейчас: " << s.duration() << ")\n";
        cout << "3. Сброс настроек\n";
        cout << "4. Назад\n";
        cout << "Выбор: ";
        choice = read_int(set_difficulty, set_back);
        switch (choice) {
            case set_difficulty: {
                const vector<string>& list = s.difficulties();
                if (list.empty()) {
                    cout << "Список сложностей пуст (проверьте difficulties.txt)\n";
                    break;
                }
                for (size_t i = 0; i < list.size(); ++i) {
                    cout << "  " << (i + 1) << ". " << list[i] << "\n";
                }
                cout << "Выберите пункт: ";
                int idx = read_int(1, (int)list.size());
                if (s.set_diff(list[idx - 1])) {
                    cout << "Сложность установлена: " << list[idx - 1] << "\n";
                }
                break;
            }
            case set_duration: {
                cout << "Продолжительность (" << Settings::min_duration
                     << ".." << Settings::max_duration << "): ";
                s.set_dura(read_int(Settings::min_duration, Settings::max_duration));
                break;
            }
            case set_reset: {
                s.reset();
                s.save();
                cout << "Настройки сброшены\n";
                break;
            }
            case set_back: {
                break;
            }
            default: {
                break;
            }
        }
    }
    s.save();
}
int main() {
    {
        error_code ec;
        filesystem::path source(__FILE__);
        if (source.is_absolute() && std::filesystem::exists(source.parent_path(), ec)) {
            std::filesystem::current_path(source.parent_path(), ec);
        }
    }
    Settings settings;
    PlayerProfile profile;
    int choice = menu_start;
    while (choice != menu_exit) {
        cout << "\nЛошади и гонки\n";
        cout << "1. Начать игру\n";
        cout << "2. Загрузить игру\n";
        cout << "3. Удалить сохранение\n";
        cout << "4. Конструктор лошадей\n";
        cout << "5. Рейтинг игрока\n";
        cout << "6. Настройки\n";
        cout << "7. О программе\n";
        cout << "8. Выход\n";
        cout << "Выбор: ";
        choice = read_int(menu_start, menu_exit);
        switch (choice) {
            case menu_start: {
                Game game(settings, profile);
                game.new_game();
                game.run();
                break;
            }
            case menu_load: {
                Game game(settings, profile);
                if (game.load_interactive()) {
                    game.run();
                }
                break;
            }
            case menu_delete: {
                delete_save_interactive();
                break;
            }
            case menu_constructor: {
                horse_constructor_menu();
                break;
            }
            case menu_rating: {
                show_player_rating(profile);
                break;
            }
            case menu_settings: {
                show_settings(settings);
                break;
            }
            case menu_about: {
                cout << "Версия 0.07. Автор: Кузьмин Андрей\n";
                cout << "Новое: конструктор лошадей и рейтинг игрока.\n";
                break;
            }
            case menu_exit: {
                break;
            }
            default: {
                break;
            }
        }
    }
    return 0;
}
