#ifndef REGISTRATION_HASH_TABLE_H
#define REGISTRATION_HASH_TABLE_H

#include <cstddef>
#include <string>

struct ParkedNode;

class RegistrationHashTable
{
public:
    static const std::size_t BUCKET_COUNT = 127;

    RegistrationHashTable();
    ~RegistrationHashTable();

    RegistrationHashTable(const RegistrationHashTable &) = delete;
    RegistrationHashTable &operator=(const RegistrationHashTable &) = delete;

    bool insert(const std::string &registration, ParkedNode *vehicle);
    ParkedNode *find(const std::string &registration) const;
    bool remove(const std::string &registration);
    void clear();
    std::size_t size() const;

private:
    struct Entry
    {
        std::string registration;
        ParkedNode *vehicle;
        Entry *next;
    };

    Entry *buckets[BUCKET_COUNT];
    std::size_t entryCount;

    static std::string normalize(const std::string &registration);
    static std::size_t hash(const std::string &registration);
};

#endif
