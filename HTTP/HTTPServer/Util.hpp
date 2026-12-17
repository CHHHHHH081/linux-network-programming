#pragma once
#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <filesystem>

class Util
{
public:
    static unsigned long long GetFileSize(const std::string &path)
    {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file)
            return 0;
        std::streamsize size = file.tellg();
        if (size < 0)
            return 0;
        return static_cast<unsigned long long>(size);
    }
    static bool ReadContentFile(const std::string filename, std::string &out)
    {
        std::ifstream file(filename, std::ios::binary);
        if (!file)
            return false;
        file.seekg(0, std::ios::end);
        std::streamsize size = file.tellg();
        if (size < 0)
            return false;
        file.seekg(0, std::ios::beg);
        out.resize(static_cast<size_t>(size), '\0');
        if (size > 0)
        {
            file.read(&out[0], size);
            if (file.gcount() != size)
                return false;
        }
        return true;
    }
    static bool ReadOneline(std::string &reqstr, std::string *out, const std::string &sep)
    {
        size_t pos = reqstr.find(sep);
        if (pos == std::string::npos)
            return false;
        *out = reqstr.substr(0, pos);
        reqstr.erase(0, pos + sep.size());
        return true;
    }
};
