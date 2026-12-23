#include "DSA/RegistrationHashTable.h"

#include "ParkingSystem.h"

#include <cctype>
#include <new>

RegistrationHashTable::RegistrationHashTable() : entryCount(0)
{
    for (std::size_t i = 0; i < BUCKET_COUNT; ++i)
        buckets[i] = nullptr;
}

RegistrationHashTable::~RegistrationHashTable()
{
    clear();
}

std::string RegistrationHashTable::normalize(const std::string &registration)
{
    std::size_t first = registration.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return "";
    std::size_t last = registration.find_last_not_of(" \t\r\n");
    std::string normalized = registration.substr(first, last - first + 1);
    for (std::size_t i = 0; i < normalized.size(); ++i)
        normalized[i] = static_cast<char>(
            std::toupper(static_cast<unsigned char>(normalized[i])));
    return normalized;
}

std::size_t RegistrationHashTable::hash(const std::string &registration)
{
    std::size_t value = 5381;
    for (std::size_t i = 0; i < registration.size(); ++i)
        value = ((value << 5) + value) + static_cast<unsigned char>(registration[i]);
    return value % BUCKET_COUNT;
}

bool RegistrationHashTable::insert(const std::string &registration, ParkedNode *vehicle)
{
    std::string key = normalize(registration);
    std::size_t bucket = hash(key);
    for (Entry *entry = buckets[bucket]; entry != nullptr; entry = entry->next)
        if (entry->registration == key)
            return false;

    Entry *entry = new (std::nothrow) Entry;
    if (entry == nullptr)
        return false;
    entry->registration = key;
    entry->vehicle = vehicle;
    entry->next = buckets[bucket];
    buckets[bucket] = entry;
    ++entryCount;
    return true;
}

ParkedNode *RegistrationHashTable::find(const std::string &registration) const
{
    std::string key = normalize(registration);
    std::size_t bucket = hash(key);
    for (Entry *entry = buckets[bucket]; entry != nullptr; entry = entry->next)
        if (entry->registration == key)
            return entry->vehicle;
    return nullptr;
}

bool RegistrationHashTable::remove(const std::string &registration)
{
    std::string key = normalize(registration);
    std::size_t bucket = hash(key);
    Entry *previous = nullptr;
    Entry *current = buckets[bucket];
    while (current != nullptr)
    {
        if (current->registration == key)
        {
            if (previous == nullptr)
                buckets[bucket] = current->next;
            else
                previous->next = current->next;
            delete current;
            --entryCount;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}

void RegistrationHashTable::clear()
{
    for (std::size_t i = 0; i < BUCKET_COUNT; ++i)
    {
        while (buckets[i] != nullptr)
        {
            Entry *oldEntry = buckets[i];
            buckets[i] = oldEntry->next;
            delete oldEntry;
        }
    }
    entryCount = 0;
}

std::size_t RegistrationHashTable::size() const
{
    return entryCount;
}
