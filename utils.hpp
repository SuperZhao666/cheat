#pragma once
#include <filesystem> 
#include <string> 
#include <fstream>
#include "skStr.h"
#include "json.hpp"

using json = nlohmann::json;

/**
 * @brief 从JSON文件读取指定字段的值
 * 
 * @param path JSON文件路径
 * @param section 要读取的字段名
 * @return 字段值字符串
 */
inline std::string ReadFromJson(const std::string& path, const std::string& section) 
{
    std::error_code ec;
    
    if (!std::filesystem::exists(path))
    {
        return std::string(skCrypt("File Not Found"));
    }
    
    std::ifstream file(path);
    if (!file.is_open())
    {
        return std::string(skCrypt("File Not Found"));
    }
    
    try
    {
        json data = json::parse(file);
        if (data.contains(section))
        {
            return data[section].get<std::string>();
        }
        return std::string();
    }
    catch (const json::exception& e)
    {
        return std::string();
    }
}

/**
 * @brief 检查JSON文件中是否存在指定字段
 * 
 * @param path JSON文件路径
 * @param section 要检查的字段名
 * @return true 字段存在
 * @return false 字段不存在或文件不存在
 */
inline bool CheckIfJsonKeyExists(const std::string& path, const std::string& section) 
{
    if (!std::filesystem::exists(path))
    {
        return false;
    }
    
    std::ifstream file(path);
    if (!file.is_open())
    {
        return false;
    }
    
    try
    {
        json data = json::parse(file);
        return data.contains(section);
    }
    catch (const json::exception& e)
    {
        return false;
    }
}

/**
 * @brief 写入数据到JSON文件
 * 
 * @param path JSON文件路径
 * @param name 字段名
 * @param value 字段值
 * @param userpass 是否同时写入第二个字段
 * @param name2 第二个字段名（可选）
 * @param value2 第二个字段值（可选）
 * @return true 写入成功
 * @return false 写入失败
 */
inline bool WriteToJson(const std::string& path, const std::string& name, const std::string& value, 
                        bool userpass = false, const std::string& name2 = "", const std::string& value2 = "") 
{
    json file;
    
    try
    {
        if (!userpass) 
        {
            file[name] = value;
        }
        else
        {
            file[name] = value;
            file[name2] = value2;
        }

        std::ofstream jsonfile(path, std::ios::out);
        if (!jsonfile.is_open())
        {
            return false;
        }
        
        jsonfile << file.dump(4);
        jsonfile.close();
        
        return std::filesystem::exists(path);
    }
    catch (const std::exception& e)
    {
        return false;
    }
}
