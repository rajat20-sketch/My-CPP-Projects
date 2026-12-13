
#include <ctime>
#include <fstream>
#include <iostream>
#include <list>
#include <sstream>
#include <string>
#include <unordered_map>
using namespace std;

const size_t CAPACITY = 100;         
const char* FILE_NAME = "minikv.txt"; 

struct Item {
    string key, value;
    time_t expiry; 
};

list<Item> items;                                 
unordered_map<string, list<Item>::iterator> table; 

void removeKey(const string& key) {
    auto found = table.find(key);
    if (found == table.end()) return;
    auto position = found->second;
    table.erase(found);
    items.erase(position);
}


Item* findKey(const string& key) {
    auto found = table.find(key);
    if (found == table.end()) return nullptr;
    auto position = found->second;
    if (position->expiry != 0 && time(nullptr) >= position->expiry) {
        removeKey(key);
        return nullptr;
    }
    items.splice(items.begin(), items, position); 
    return &items.front();
}

void setKey(const string& key, const string& value, time_t expiry = 0) {
    removeKey(key);
    if (items.size() >= CAPACITY) {
        string oldest = items.back().key;
        removeKey(oldest); 
    }
    items.push_front({key, value, expiry});
    table[key] = items.begin();
}

bool saveFile() {
    ofstream file(FILE_NAME);
   
    for (auto it = items.rbegin(); it != items.rend(); ++it)
        file << it->key << ' ' << static_cast<long long>(it->expiry) << ' '
             << it->value << '\n';
    file.flush();
    return file.good();
}

void loadFile() {
    ifstream file(FILE_NAME);
    string key, value;
    long long expiry;
    while (file >> key >> expiry && getline(file >> ws, value))
        if (expiry == 0 || expiry > static_cast<long long>(time(nullptr)))
            setKey(key, value, static_cast<time_t>(expiry));
}

int main() {
    loadFile();
    cout << "MiniKV\n"
         << "Commands: SET key value | GET key | DEL key\n"
         << "          EXPIRE key seconds | EXIT\n";

    string line;
    while (cout << "> " && getline(cin, line)) {
        istringstream input(line);
        string command, key;
        input >> command >> key;
        for (char& c : command)
            if (c >= 'a' && c <= 'z') c -= 32; 

        if (command == "EXIT") break;

        if (command == "SET") {
            string value;
            if (getline(input >> ws, value) && !value.empty()) {
                setKey(key, value);
                cout << "OK\n";
            } else {
                cout << "Use: SET key value\n";
            }
        } else if (command == "GET" && !key.empty()) {
            Item* item = findKey(key);
            cout << (item ? item->value : "(not found)") << '\n';
        } else if (command == "DEL" && !key.empty()) {
            bool exists = findKey(key) != nullptr;
            removeKey(key);
            cout << (exists ? "Deleted\n" : "(not found)\n");
        } else if (command == "EXPIRE" && !key.empty()) {
            int seconds = 0;
            if (!(input >> seconds) || seconds <= 0 || seconds > 31536000) {
                cout << "Use: EXPIRE key seconds\n";
            } else if (Item* item = findKey(key)) {
                item->expiry = time(nullptr) + seconds;
                cout << "OK\n";
            } else {
                cout << "(not found)\n";
            }
        } else {
            cout << "Unknown command\n";
        }
    }
    cout << (saveFile() ? "Data saved.\n" : "Could not save data.\n");
}
