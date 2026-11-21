/** @file Card.cpp
 *  @brief The cards of the Doppelkopf deck.
 *  @author DokoCount
 */
#include "doko_core/Card.h"

namespace doko
{

namespace
{

constexpr char SuitLetters[ SuitCount ] = { 'C', 'S', 'H', 'D' };                  ///< the suits in codes
constexpr char RankLetters[ RankCount ] = { '9', 'J', 'Q', 'K', 'T', 'A' };        ///< the ranks in codes
constexpr int  RankPoints[ RankCount ]  = { 0, 2, 3, 4, 10, 11 };                  ///< TSR 2.2.2

} // namespace

int points( Card card )
{
    return RankPoints[ static_cast<int>( card.m_rank ) ];
}

int points( const std::vector<Card> &cards )
{
    int sum = 0;
    for ( const Card &c : cards )
        sum += points( c );
    return sum;
}

int kindOf( Card card )
{
    return static_cast<int>( card.m_suit ) * RankCount + static_cast<int>( card.m_rank );
}

Card cardOfKind( int kind )
{
    return { static_cast<SuitE>( kind / RankCount ), static_cast<RankE>( kind % RankCount ) };
}

std::string code( Card card )
{
    return { SuitLetters[ static_cast<int>( card.m_suit ) ], RankLetters[ static_cast<int>( card.m_rank ) ] };
}

std::optional<Card> parseCard( std::string_view text )
{
    if ( text.size() != 2 )
        return std::nullopt;
    int suit = -1;
    int rank = -1;
    for ( int s = 0; s < SuitCount; ++s )
        if ( SuitLetters[ s ] == text[ 0 ] )
            suit = s;
    for ( int r = 0; r < RankCount; ++r )
        if ( RankLetters[ r ] == text[ 1 ] )
            rank = r;
    if ( suit < 0 || rank < 0 )
        return std::nullopt;
    return Card{ static_cast<SuitE>( suit ), static_cast<RankE>( rank ) };
}

std::vector<Card> parseCards( std::string_view text )
{
    std::vector<Card> cards;
    size_t            at = 0;
    while ( at < text.size() )
    {
        while ( at < text.size() && text[ at ] == ' ' )
            ++at;
        size_t end = at;
        while ( end < text.size() && text[ end ] != ' ' )
            ++end;
        if ( const std::optional<Card> card = parseCard( text.substr( at, end - at ) ) )
            cards.push_back( *card );
        at = end;
    }
    return cards;
}

std::vector<Card> makeDeck( bool nines )
{
    std::vector<Card> deck;
    for ( int copy = 0; copy < 2; ++copy )
        for ( int kind = 0; kind < KindCount; ++kind )
        {
            const Card card = cardOfKind( kind );
            if ( nines || card.m_rank != RankE::NINE )
                deck.push_back( card );
        }
    return deck;
}

} // namespace doko
