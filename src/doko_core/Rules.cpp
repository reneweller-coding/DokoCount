/** @file Rules.cpp
 *  @brief The order of the cards after the TSR.
 *  @author DokoCount
 */
#include "doko_core/Rules.h"

#include <algorithm>

namespace doko
{

namespace
{

constexpr Card HeartTen = { SuitE::HEARTS, RankE::TEN }; ///< the Dulle

/** @brief The trump suit of a colour solo, if the game is one.
 *  @param[in] type the kind of game
 *  @param[out] suit the trump suit
 *  @return true for NORMAL and the four colour solos (NORMAL counts as Karo)
 */
bool colourTrumps( GameTypeE type, SuitE &suit )
{
    switch ( type )
    {
    case GameTypeE::NORMAL:
    case GameTypeE::SOLO_DIAMONDS: suit = SuitE::DIAMONDS; return true;
    case GameTypeE::SOLO_CLUBS: suit = SuitE::CLUBS; return true;
    case GameTypeE::SOLO_SPADES: suit = SuitE::SPADES; return true;
    case GameTypeE::SOLO_HEARTS: suit = SuitE::HEARTS; return true;
    default: return false;
    }
}

/** @brief The rank of a plain card: Ass, Zehn, König, Dame, Bube, Neun in that order, highest first.
 *  @param[in] rank the rank
 *  @return a number, higher is stronger
 */
int plainStrength( RankE rank )
{
    switch ( rank )
    {
    case RankE::ACE: return 6;
    case RankE::TEN: return 5;
    case RankE::KING: return 4;
    case RankE::QUEEN: return 3;
    case RankE::JACK: return 2;
    case RankE::NINE: return 1;
    }
    return 0;
}

/** @brief The order of the suits among the queens and jacks: Kreuz, Pik, Herz, Karo (TSR 2.3.4).
 *  @param[in] suit the suit
 *  @return 3 for Kreuz down to 0 for Karo
 */
int suitStrength( SuitE suit )
{
    return 3 - static_cast<int>( suit );
}

} // namespace

bool isTrump( Card card, GameTypeE type )
{
    SuitE trumpSuit = SuitE::DIAMONDS;
    if ( colourTrumps( type, trumpSuit ) )
        return card == HeartTen || card.m_rank == RankE::QUEEN || card.m_rank == RankE::JACK ||
               card.m_suit == trumpSuit;
    if ( type == GameTypeE::SOLO_QUEENS )
        return card.m_rank == RankE::QUEEN;
    if ( type == GameTypeE::SOLO_JACKS )
        return card.m_rank == RankE::JACK;
    return false;
}

int followGroup( Card card, GameTypeE type )
{
    return isTrump( card, type ) ? TrumpGroup : static_cast<int>( card.m_suit );
}

int strength( Card card, GameTypeE type )
{
    if ( !isTrump( card, type ) )
        return plainStrength( card.m_rank );
    SuitE trumpSuit = SuitE::DIAMONDS;
    if ( colourTrumps( type, trumpSuit ) )
    {
        // TSR 2.3.4 / 2.3.5: Herz-Zehn, queens, jacks, then Ass, Zehn, König, Neun of the trump suit.
        if ( card == HeartTen )
            return 100;
        if ( card.m_rank == RankE::QUEEN )
            return 90 + suitStrength( card.m_suit );
        if ( card.m_rank == RankE::JACK )
            return 80 + suitStrength( card.m_suit );
        return plainStrength( card.m_rank );
    }
    // TSR 2.3.6: queens or jacks in the order of the suits.
    return suitStrength( card.m_suit );
}

bool beats( Card later, Card best, GameTypeE type, const RulesT &rules )
{
    const int laterGroup = followGroup( later, type );
    const int bestGroup  = followGroup( best, type );
    if ( laterGroup != bestGroup )
        return laterGroup == TrumpGroup; // a trump takes a plain card; a discard never wins
    // House rules Schweine and Hyperschweine: once in force, the Karo-Asse are above the Herz-Zehn and the
    // Karo-Könige above them (in games with Karo trumps).
    if ( rules.m_swinesLive && ( type == GameTypeE::NORMAL || type == GameTypeE::SOLO_DIAMONDS ) && !( later == best ) )
    {
        const Card fox  = { SuitE::DIAMONDS, RankE::ACE };
        const Card king = { SuitE::DIAMONDS, RankE::KING };
        if ( rules.m_hyperLive && ( later == king || best == king ) )
            return later == king;
        if ( later == fox )
            return true;
        if ( best == fox )
            return false;
    }
    if ( later == best )
        // Two equal cards: the earlier one wins (TSR 5.3.3), the Herz-Zehn too unless the house rule says otherwise.
        return rules.m_secondTenBeatsFirst && later == HeartTen && isTrump( later, type );
    return strength( later, type ) > strength( best, type );
}

int trickWinner( const std::array<Card, PlayerCount> &cards, GameTypeE type, const RulesT &rules )
{
    int winner = 0;
    for ( int i = 1; i < PlayerCount; ++i )
        if ( beats( cards[ i ], cards[ winner ], type, rules ) )
            winner = i;
    return winner;
}

std::vector<Card> legalCards( const std::vector<Card> &hand, const Card *led, GameTypeE type )
{
    if ( led == nullptr )
        return hand;
    const int         group = followGroup( *led, type );
    std::vector<Card> follow;
    for ( const Card &c : hand )
        if ( followGroup( c, type ) == group )
            follow.push_back( c );
    // Who cannot follow may play anything (TSR 5.2.3).
    return follow.empty() ? hand : follow;
}

bool mayPlay( const std::vector<Card> &hand, Card card, const Card *led, GameTypeE type )
{
    const std::vector<Card> legal = legalCards( hand, led, type );
    return std::find( legal.begin(), legal.end(), card ) != legal.end();
}

int groupSize( int group, GameTypeE type, const RulesT &rules )
{
    int count = 0;
    for ( const Card &c : makeDeck( rules.m_nines ) )
        if ( followGroup( c, type ) == group )
            ++count;
    return count;
}

std::vector<Card> trumpOrder( GameTypeE type, const RulesT &rules )
{
    std::vector<Card> trumps;
    for ( int kind = 0; kind < KindCount; ++kind )
    {
        const Card c = cardOfKind( kind );
        if ( isTrump( c, type ) && ( rules.m_nines || c.m_rank != RankE::NINE ) )
            trumps.push_back( c );
    }
    std::stable_sort( trumps.begin(), trumps.end(),
                      [type]( Card a, Card b ) { return strength( a, type ) > strength( b, type ); } );
    return trumps;
}

} // namespace doko
