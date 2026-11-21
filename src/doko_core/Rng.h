/** @file Rng.h
 *  @brief A small random number generator that gives the same numbers on every compiler and system.
 *
 *  std::shuffle and the standard distributions are free to differ between libraries; a task must come out the same
 *  from the same seed on Windows and on the phone, so the shuffling is done here (xoshiro256**, seeded by
 *  splitmix64).
 *
 *  @author DokoCount
 */
#pragma once

#include <cstdint>
#include <utility>
#include <vector>

namespace doko
{

/** xoshiro256** by Blackman and Vigna. */
class Rng
{
public:
    /** @brief Seeds the generator.
     *  @param[in] seed any number; the same seed gives the same sequence
     */
    explicit Rng( std::uint64_t seed = 1 )
    {
        std::uint64_t s = seed;
        for ( std::uint64_t &word : m_state )
        {
            // splitmix64
            s += 0x9E3779B97F4A7C15ull;
            std::uint64_t z = s;
            z               = ( z ^ ( z >> 30 ) ) * 0xBF58476D1CE4E5B9ull;
            z               = ( z ^ ( z >> 27 ) ) * 0x94D049BB133111EBull;
            word            = z ^ ( z >> 31 );
        }
    }

    /** @brief The next 64 random bits.
     *  @return the number
     */
    std::uint64_t next()
    {
        const std::uint64_t result = rotl( m_state[ 1 ] * 5, 7 ) * 9;
        const std::uint64_t t      = m_state[ 1 ] << 17;
        m_state[ 2 ] ^= m_state[ 0 ];
        m_state[ 3 ] ^= m_state[ 1 ];
        m_state[ 1 ] ^= m_state[ 2 ];
        m_state[ 0 ] ^= m_state[ 3 ];
        m_state[ 2 ] ^= t;
        m_state[ 3 ] = rotl( m_state[ 3 ], 45 );
        return result;
    }

    /** @brief A number from 0 to n - 1 (Lemire's method without the rejection step; the bias is below 2^-32).
     *  @param[in] n how many values, at least 1
     *  @return the number
     */
    int below( int n )
    {
        return static_cast<int>( ( ( next() >> 32 ) * static_cast<std::uint64_t>( n ) ) >> 32 );
    }

    /** @brief A number from 0 to 1, 1 excluded.
     *  @return the number
     */
    double unit() { return static_cast<double>( next() >> 11 ) * ( 1.0 / 9007199254740992.0 ); }

    /** @brief Whether something with this chance happens.
     *  @param[in] chance 0 to 1
     *  @return true with that chance
     */
    bool chance( double chance ) { return unit() < chance; }

    /** @brief Shuffles a list (Fisher-Yates).
     *  @param[in,out] items the list
     */
    template <typename ItemT>
    void shuffle( std::vector<ItemT> &items )
    {
        for ( int i = static_cast<int>( items.size() ) - 1; i > 0; --i )
            std::swap( items[ i ], items[ below( i + 1 ) ] );
    }

private:
    /** @brief Rotates the bits of a word to the left.
     *  @param[in] x the word
     *  @param[in] k by how many bits
     *  @return the rotated word
     */
    static std::uint64_t rotl( std::uint64_t x, int k ) { return ( x << k ) | ( x >> ( 64 - k ) ); }

    std::uint64_t m_state[ 4 ] = {}; ///< the generator's state
};

} // namespace doko
