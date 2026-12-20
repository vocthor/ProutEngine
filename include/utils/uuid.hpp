#pragma once

#include <cstdint>
#include <random>

class Uuid
{
public:
    static inline std::uint64_t generate64()
    {
        // Un générateur par thread, construit une seule fois.
        // mt19937 n'est pas thread-safe : un simple `static` créerait une data race
        // le jour où des entités seront créées depuis un autre thread.
        thread_local std::mt19937_64 rng = []
        {
            std::random_device rd;
            std::seed_seq seed{rd(), rd(), rd(), rd()};
            return std::mt19937_64(seed);
        }();
        return rng();
    }
};