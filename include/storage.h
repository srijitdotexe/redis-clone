#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include <unordered_map>

class Storage {
private:
    std::unordered_map<std::string, std::string> data;

public:
    void set(const std::string& key, const std::string& value);

    bool get(const std::string& key, std::string& value) const;

    bool del(const std::string& key);
};

#endif
