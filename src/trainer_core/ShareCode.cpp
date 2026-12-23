/** @file ShareCode.cpp
 *  @brief „Partie teilen“ (see ShareCode.h).
 *  @author DokoCount
 */
#include "trainer_core/ShareCode.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace trainer
{

namespace
{

constexpr int           Version  = 1;                      ///< the layout of the bits below
constexpr int           SeedBits = 40;                     ///< the seed's bits
constexpr std::uint64_t SeedMost = 1ull << SeedBits;       ///< the first seed too large for a code
constexpr int           DataBits = 87;                     ///< the bits that say something
constexpr int           Bits     = 5 * ShareLength;        ///< all bits; those after DataBits check the others
constexpr int           Shift    = 128;                    ///< added to the game points, which may be negative

/** The bits of a code, written and read in the same order. */
class BitsT
{
public:
    /** @brief Writes a number.
     *  @param[in] value the number
     *  @param[in] count its bits
     */
    void put( std::uint64_t value, int count )
    {
        for ( int i = count - 1; i >= 0; --i )
            m_bit[ m_at++ ] = ( value >> i ) & 1;
    }

    /** @brief Reads a number.
     *  @param[in] count its bits
     *  @return the number
     */
    std::uint64_t get( int count )
    {
        std::uint64_t v = 0;
        for ( int i = 0; i < count; ++i )
            v = v << 1 | ( m_bit[ m_at++ ] ? 1u : 0u );
        return v;
    }

    /** @brief The check over the first DataBits bits.
     *  @return Bits - DataBits bits
     */
    std::uint64_t check() const
    {
        std::uint64_t h = 0xCBF29CE484222325ull; // FNV-1a over the bits, folded
        for ( int i = 0; i < DataBits; ++i )
            h = ( h ^ ( m_bit[ i ] ? 2u : 1u ) ) * 0x100000001B3ull;
        h ^= h >> 32;
        h ^= h >> 16;
        return h & ( ( 1u << ( Bits - DataBits ) ) - 1 );
    }

    std::array<bool, Bits> m_bit = {}; ///< the bits
    int                    m_at  = 0;  ///< the next one
};

/** @brief The value of a sign.
 *  @param[in] sign the sign, small or capital
 *  @return 0 to 31, or -1
 */
int valueOf( char sign )
{
    char c = static_cast<char>( std::toupper( static_cast<unsigned char>( sign ) ) );
    c      = c == 'O' ? '0' : c == 'I' || c == 'L' ? '1' : c;
    if ( c == '\0' )
        return -1;
    const char *at = std::strchr( ShareSigns, c );
    return at ? static_cast<int>( at - ShareSigns ) : -1;
}

/** @brief Reads exactly ShareLength signs.
 *  @param[in] signs the signs, without dashes
 *  @return the game, or nothing
 */
std::optional<SharedGameT> readSigns( const std::string &signs )
{
    if ( signs.size() != static_cast<size_t>( ShareLength ) )
        return {};
    BitsT b;
    for ( const char s : signs )
    {
        const int v = valueOf( s );
        if ( v < 0 )
            return {};
        b.put( static_cast<std::uint64_t>( v ), 5 );
    }
    b.m_at = DataBits;
    if ( b.get( Bits - DataBits ) != b.check() )
        return {};
    b.m_at = 0;
    if ( b.get( 4 ) != Version )
        return {};
    SharedGameT         g;
    const std::uint64_t rules     = b.get( 12 );
    g.m_rules.m_nines               = rules & 1;
    g.m_rules.m_secondTenBeatsFirst = rules >> 1 & 1;
    g.m_rules.m_specialPoints       = rules >> 2 & 1;
    g.m_rules.m_swines              = rules >> 3 & 1;
    g.m_rules.m_swinesCovert        = rules >> 4 & 1;
    g.m_rules.m_karlchenCaught      = rules >> 5 & 1;
    g.m_rules.m_hyper               = rules >> 6 & 1;
    g.m_rules.m_poverty             = rules >> 7 & 1;
    if ( rules >> 8 )
        return {}; // a rule this version does not know
    g.m_level = static_cast<int>( b.get( 3 ) );
    for ( int &c : g.m_cast )
        c = static_cast<int>( b.get( 3 ) );
    g.m_dealer          = static_cast<int>( b.get( 2 ) );
    g.m_seed            = b.get( SeedBits );
    g.m_other.m_set     = true;
    g.m_other.m_party   = b.get( 1 ) ? doko::PartyE::KONTRA : doko::PartyE::RE;
    g.m_other.m_augen   = static_cast<int>( b.get( 8 ) );
    g.m_other.m_points  = static_cast<int>( b.get( 8 ) ) - Shift;
    const bool distinct = g.m_cast[ 0 ] != g.m_cast[ 1 ] && g.m_cast[ 0 ] != g.m_cast[ 2 ] &&
                          g.m_cast[ 1 ] != g.m_cast[ 2 ];
    if ( g.m_level >= doko::LevelCount || !distinct || g.m_other.m_augen > doko::DeckPoints )
        return {};
    return g;
}

} // namespace

std::optional<SharedGameT> sharedGame( const doko::Round &round )
{
    if ( !round.m_game || !round.m_game->isOver() || round.m_setup.m_duty || round.m_seed >= SeedMost )
        return {};
    SharedGameT g;
    g.m_rules               = round.m_rules;
    g.m_level               = round.m_level;
    g.m_cast                = round.m_cast;
    g.m_dealer              = round.m_dealer;
    g.m_seed                = round.m_seed;
    const doko::ScoreT s    = round.m_game->score();
    g.m_other.m_set         = true;
    g.m_other.m_party       = round.m_game->partyOf( 0 );
    g.m_other.m_augen       = round.m_game->pointsOf( g.m_other.m_party );
    g.m_other.m_points      = s.m_playerScores[ 0 ];
    return g;
}

std::string shareCode( const SharedGameT &game )
{
    const doko::RulesT &r = game.m_rules;
    BitsT               b;
    b.put( Version, 4 );
    b.put( ( r.m_nines ? 1u : 0u ) | ( r.m_secondTenBeatsFirst ? 2u : 0u ) | ( r.m_specialPoints ? 4u : 0u ) |
               ( r.m_swines ? 8u : 0u ) | ( r.m_swinesCovert ? 16u : 0u ) | ( r.m_karlchenCaught ? 32u : 0u ) |
               ( r.m_hyper ? 64u : 0u ) | ( r.m_poverty ? 128u : 0u ), // a Pflichtsolo is not shared, nor its rule
           12 );
    b.put( static_cast<std::uint64_t>( game.m_level ), 3 );
    for ( const int c : game.m_cast )
        b.put( static_cast<std::uint64_t>( c ), 3 );
    b.put( static_cast<std::uint64_t>( game.m_dealer ), 2 );
    b.put( game.m_seed, SeedBits );
    b.put( game.m_other.m_party == doko::PartyE::KONTRA ? 1 : 0, 1 );
    b.put( static_cast<std::uint64_t>( game.m_other.m_augen ), 8 );
    b.put( static_cast<std::uint64_t>( std::clamp( game.m_other.m_points + Shift, 0, 255 ) ), 8 );
    b.put( b.check(), Bits - DataBits );
    b.m_at = 0;
    std::string out;
    for ( int i = 0; i < ShareLength; ++i )
    {
        if ( i > 0 && i % ShareGroup == 0 )
            out += '-';
        out += ShareSigns[ b.get( 5 ) ];
    }
    return out;
}

std::string shareSigns( const std::string &text )
{
    // A whole code somewhere in a message: groups of five with dashes between them.
    const size_t whole = ShareLength + ShareLength / ShareGroup - 1;
    for ( size_t from = 0; from + whole <= text.size(); ++from )
    {
        std::string signs;
        for ( size_t i = 0; i < whole; ++i )
        {
            const char c = text[ from + i ];
            if ( i % ( ShareGroup + 1 ) == static_cast<size_t>( ShareGroup ) ? c != '-' : valueOf( c ) < 0 )
                break;
            if ( c != '-' )
                signs += ShareSigns[ valueOf( c ) ];
        }
        if ( signs.size() == static_cast<size_t>( ShareLength ) && readSigns( signs ) )
            return signs;
    }
    // Else what was typed: every sign that can belong to a code.
    std::string signs;
    for ( const char c : text )
        if ( valueOf( c ) >= 0 && signs.size() < static_cast<size_t>( ShareLength ) )
            signs += ShareSigns[ valueOf( c ) ];
    return signs;
}

std::optional<SharedGameT> parseShareCode( const std::string &text )
{
    return readSigns( shareSigns( text ) );
}

doko::Round sharedRound( const SharedGameT &game )
{
    doko::Round r;
    r.m_level     = game.m_level;
    r.m_dealer    = game.m_dealer;
    r.m_dealAgain = true; // the dealer named deals
    r.m_cast      = game.m_cast;
    r.deal( game.m_rules, game.m_seed );
    r.m_practice = true;
    r.m_other    = game.m_other;
    return r;
}

} // namespace trainer
