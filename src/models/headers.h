#ifndef NETWORK_MODELS_HEADERS_H
#define NETWORK_MODELS_HEADERS_H

#include <string>
#include <map>
#include <vector>

namespace network {

class Headers {
public:
    Headers() = default;
    
    std::string get(const std::string& name) const;
    std::vector<std::string> getAll(const std::string& name) const;
    void set(const std::string& name, const std::string& value);
    void add(const std::string& name, const std::string& value);
    void remove(const std::string& name);
    bool has(const std::string& name) const;
    
    std::map<std::string, std::string>::const_iterator begin() const { return headers_.begin(); }
    std::map<std::string, std::string>::const_iterator end() const { return headers_.end(); }
    size_t size() const { return headers_.size(); }
    void clear() { headers_.clear(); }
    
private:
    std::map<std::string, std::string> headers_;
};

}

#endif
