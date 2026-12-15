
#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include <unordered_map>
#include <mutex>

class Storage {
private:
    std::unordered_map<std::string, std::string> data;

    // Protects the shared key-value map
    mutable std::mutex mutex_;

public:
    void set(const std::string& key, const std::string& value);

    bool get(const std::string& key, std::string& value) const;

    bool del(const std::string& key);
};

#endif
