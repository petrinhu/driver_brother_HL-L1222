#ifndef PRINT_JOB_HPP
#define PRINT_JOB_HPP

#include <vector>
#include <string>
#include <cstdint>

struct PrintJob {
    uint32_t id;
    std::string name;
    std::vector<uint8_t> raw_data;
    
    PrintJob(uint32_t _id, std::string _name, std::vector<uint8_t> _data)
        : id(_id), name(std::move(_name)), raw_data(std::move(_data)) {}
};

#endif // PRINT_JOB_HPP
