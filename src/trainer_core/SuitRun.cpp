/** @file SuitRun.cpp
 *  @brief The chance that a plain-suit card goes through, by dealing the unseen cards at random.
 *
 *  Only the cards of the led suit decide; the other groups matter through the hand sizes and the voids. All fitting
 *  deals are equally likely, so the split of the led suit among the three others (how many each gets) has the
 *  weight of the number of deals with that split: the ways to share the suit's cards times the ways to fill the
 *  rest of the hands from the other groups. Those weights are counted exactly over the groups (a small table of
 *  hand fillings); a deal draws a split by its weight and then which cards of the suit each one gets.
 *
 *  @author DokoCount
 */
#include "trainer_core/SuitRun.h"

#include "doko_core/Rng.h"

#include <algorithm>
#include <cmath>

namespace trainer
{

using doko::Card;

namespace
{

constexpr int Seats = 3; ///< the other players

/** One way to share the led suit: how many cards each of the three others gets, and its weight. */
struct SplitT
{
    std::array<int, Seats> m_count  = {};  ///< cards of the suit for seats 1 to 3
    double                 m_weight = 0.0; ///< the number of fitting deals with this split
};

/** @brief n! as a floating number (at most 48).
 *  @param[in] n the number
 *  @return its factorial
 */
double factorial( int n )
{
    double f = 1.0;
    for ( int i = 2; i <= n; ++i )
        f *= i;
    return f;
}

/** @brief The ways to give n cards to three players, a, b and the rest to the third.
 *  @param[in] n the cards
 *  @param[in] a the first player's share
 *  @param[in] b the second player's share
 *  @return n! / (a! b! (n-a-b)!)
 */
double multinomial( int n, int a, int b )
{
    return factorial( n ) / ( factorial( a ) * factorial( b ) * factorial( n - a - b ) );
}

/** What the dealing needs, read from the query. */
struct UnseenT
{
    std::vector<Card>                           m_suitCards; ///< the unseen cards of the led suit
    std::array<int, doko::TrumpGroup + 1>       m_count = {}; ///< the unseen cards per group
    int                                         m_suit  = 0;  ///< the led suit's group
    bool                                        m_valid = false; ///< the hand sizes add up to the unseen cards
};

/** @brief The cards nobody has shown, sorted by group.
 *  @param[in] query what is known
 *  @return them
 */
UnseenT unseen( const SuitRunQueryT &query )
{
    UnseenT           u;
    std::vector<Card> rest = doko::makeDeck( query.m_rules.m_nines );
    for ( const std::vector<Card> *known : { &query.m_own, &query.m_played } )
        for ( const Card &c : *known )
        {
            const auto it = std::find( rest.begin(), rest.end(), c );
            if ( it != rest.end() )
                rest.erase( it );
        }
    u.m_suit = doko::followGroup( query.m_card, doko::GameTypeE::NORMAL );
    for ( const Card &c : rest )
    {
        const int g = doko::followGroup( c, doko::GameTypeE::NORMAL );
        ++u.m_count[ g ];
        if ( g == u.m_suit )
            u.m_suitCards.push_back( c );
    }
    u.m_valid = query.m_handSizes[ 0 ] + query.m_handSizes[ 1 ] + query.m_handSizes[ 2 ] == static_cast<int>( rest.size() );
    return u;
}

/** @brief Every split of the led suit with its weight.
 *  @param[in] query what is known
 *  @param[in] u the unseen cards
 *  @return the splits with a weight above zero
 */
std::vector<SplitT> splits( const SuitRunQueryT &query, const UnseenT &u )
{
    std::vector<SplitT> out;
    if ( !u.m_valid )
        return out;
    const int h1 = query.m_handSizes[ 0 ], h2 = query.m_handSizes[ 1 ];
    // fill[a][b]: the ways to give the other groups' cards so that seat 1 holds a and seat 2 holds b of them (seat 3
    // the rest), each group only to seats not out of it.
    std::vector<std::vector<double>> fill( h1 + 1, std::vector<double>( h2 + 1, 0.0 ) );
    fill[ 0 ][ 0 ] = 1.0;
    int dealt      = 0;
    for ( int g = 0; g <= doko::TrumpGroup; ++g )
    {
        const int n = u.m_count[ g ];
        if ( g == u.m_suit || n == 0 )
            continue;
        std::vector<std::vector<double>> next( h1 + 1, std::vector<double>( h2 + 1, 0.0 ) );
        for ( int a = 0; a <= h1; ++a )
            for ( int b = 0; b <= h2; ++b )
            {
                if ( fill[ a ][ b ] == 0.0 )
                    continue;
                for ( int x = 0; x <= n && a + x <= h1; ++x )
                    for ( int y = 0; x + y <= n && b + y <= h2; ++y )
                    {
                        const int z = n - x - y;
                        if ( ( x > 0 && query.m_voids[ 0 ][ g ] ) || ( y > 0 && query.m_voids[ 1 ][ g ] ) ||
                             ( z > 0 && query.m_voids[ 2 ][ g ] ) || dealt + n - a - b - x - y > query.m_handSizes[ 2 ] )
                            continue;
                        next[ a + x ][ b + y ] += fill[ a ][ b ] * multinomial( n, x, y );
                    }
            }
        fill = next;
        dealt += n;
    }
    const int n = static_cast<int>( u.m_suitCards.size() );
    for ( int x = 0; x <= n; ++x )
        for ( int y = 0; x + y <= n; ++y )
        {
            const int z = n - x - y;
            if ( x > h1 || y > h2 || z > query.m_handSizes[ 2 ] || ( x > 0 && query.m_voids[ 0 ][ u.m_suit ] ) ||
                 ( y > 0 && query.m_voids[ 1 ][ u.m_suit ] ) || ( z > 0 && query.m_voids[ 2 ][ u.m_suit ] ) )
                continue;
            const double w = fill[ h1 - x ][ h2 - y ] * multinomial( n, x, y );
            if ( w > 0.0 )
                out.push_back( { { x, y, z }, w } );
        }
    return out;
}

/** @brief Whether a card of the led suit beats the led card.
 *  @param[in] c the card
 *  @param[in] led the led card
 *  @return true when strictly higher (an equal card loses, TSR 5.3.3)
 */
bool higher( Card c, Card led )
{
    return doko::strength( c, doko::GameTypeE::NORMAL ) > doko::strength( led, doko::GameTypeE::NORMAL );
}

/** @brief The counts the result reports besides the chance.
 *  @param[in] query what is known
 *  @param[in] u the unseen cards
 *  @param[out] r the result
 */
void describe( const SuitRunQueryT &query, const UnseenT &u, SuitRunT &r )
{
    r.m_suit   = doko::groupSize( u.m_suit, doko::GameTypeE::NORMAL, query.m_rules );
    r.m_out    = static_cast<int>( u.m_suitCards.size() );
    r.m_higher = static_cast<int>(
        std::count_if( u.m_suitCards.begin(), u.m_suitCards.end(), [&]( Card c ) { return higher( c, query.m_card ); } ) );
}

} // namespace

SuitRunT suitRunChance( const SuitRunQueryT &query, int deals, std::uint64_t seed )
{
    SuitRunT      r;
    const UnseenT u = unseen( query );
    describe( query, u, r );
    const std::vector<SplitT> all = splits( query, u );
    double                    sum = 0.0;
    for ( const SplitT &s : all )
        sum += s.m_weight;
    if ( all.empty() || sum <= 0.0 || doko::isTrump( query.m_card, doko::GameTypeE::NORMAL ) )
        return r;
    doko::Rng         rng( seed );
    std::vector<Card> cards = u.m_suitCards;
    for ( int d = 0; d < deals; ++d )
    {
        // The split by its weight, then which cards of the suit each one gets.
        double       pick  = rng.unit() * sum;
        const SplitT *split = &all.back();
        for ( const SplitT &s : all )
        {
            pick -= s.m_weight;
            if ( pick < 0.0 )
            {
                split = &s;
                break;
            }
        }
        rng.shuffle( cards );
        bool through = true;
        int  at      = 0;
        for ( int p = 0; p < Seats; ++p )
        {
            through = through && split->m_count[ p ] > 0;
            for ( int k = 0; k < split->m_count[ p ]; ++k )
                through = through && !higher( cards[ at++ ], query.m_card );
        }
        ++r.m_deals;
        r.m_through += through ? 1 : 0;
    }
    r.m_chance = r.m_deals > 0 ? static_cast<double>( r.m_through ) / r.m_deals : 0.0;
    return r;
}

double suitRunExact( const SuitRunQueryT &query )
{
    const UnseenT u = unseen( query );
    if ( doko::isTrump( query.m_card, doko::GameTypeE::NORMAL ) )
        return 0.0;
    SuitRunT r;
    describe( query, u, r );
    double all = 0.0, good = 0.0;
    for ( const SplitT &s : splits( query, u ) )
    {
        all += s.m_weight;
        // Every unseen card is in one of the three hands: a higher one out always comes.
        if ( s.m_count[ 0 ] > 0 && s.m_count[ 1 ] > 0 && s.m_count[ 2 ] > 0 && r.m_higher == 0 )
            good += s.m_weight;
    }
    return all > 0.0 ? good / all : 0.0;
}

} // namespace trainer
