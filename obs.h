#pragma once
#include <string>
#include <iostream>
#include <fstream>
#include <mutex>

extern std::mutex cout_mutex;

class IFightObserver {
public:
    virtual void on_fight(const std::string &attacker_name, const std::string& attacker_type,
                          const std::string &defender_name, const std::string& defender_type,
                          bool defender_killed) = 0;
    virtual ~IFightObserver() = default;
};

class ConsoleObserver : public IFightObserver {
public:
    void on_fight(const std::string& attacker_name, const std::string& attacker_type,
                  const std::string& defender_name, const std::string& defender_type,
                  bool defender_killed) override {
        if (defender_killed) {
            std::lock_guard<std::mutex> lock(cout_mutex);
            std::cout << "\n[БОЙ] " << attacker_type << " " << attacker_name
                      << " убил " << defender_type << " " << defender_name << std::endl;
        }
    }
};

class FileObserver : public IFightObserver {
private:
    std::string filename;
    mutable std::mutex file_mutex;

public:
    FileObserver(const std::string& filename) : filename(filename) {}

    void on_fight(const std::string& attacker_name, const std::string& attacker_type,
                  const std::string& defender_name, const std::string& defender_type,
                  bool defender_killed) override {
        if (defender_killed) {
            std::lock_guard<std::mutex> lock(file_mutex);
            std::ofstream log(filename, std::ios::app);
            if (log.is_open()) {
                log << attacker_type << " " << attacker_name
                    << " killed " << defender_type << " " << defender_name << std::endl;
            }
        }
    }
};