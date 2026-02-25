#include "../models/headers.h"
#include <algorithm>

namespace network {

std::string Headers::get(const std::string& name) const {
    auto it = headers_.find(name);
    if (it != headers_.end()) {
        return it->second;
    }
    return "";
}

std::vector<std::string> Headers::getAll(const std::string& name) const {
    std::vector<std::string> results;
    for (const auto& [key, value] : headers_) {
        if (key == name) {
            results.push_back(value);
        }
    }
    return results;
}

void Headers::set(const std::string& name, const std::string& value) {
    headers_[name] = value;
}

void Headers::add(const std::string& name, const std::string& value) {
    headers_.insert({name, value});
}

void Headers::remove(const std::string& name) {
    headers_.erase(name);
}

bool Headers::has(const std::string& name) const {
    return headers_.find(name) != headers_.end();
}

}
