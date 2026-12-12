#include "storage.h"

using namespace std;

// Insert a new key or update an existing key
void Storage::set(const string& key, const string& value) {
    data[key] = value;
}

// Retrieve a value associated with a key
bool Storage::get(const string& key, string& value) const {
    auto it = data.find(key);

    if (it == data.end()) {
        return false;
    }

    value = it->second;
    return true;
}

// Delete a key
bool Storage::del(const string& key) {
    return data.erase(key) > 0;
}
