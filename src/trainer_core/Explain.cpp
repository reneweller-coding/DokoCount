/** @file Explain.cpp
 *  @brief The principles of the lessons S1, S4, S5 and S6, and the tip's explanation built on them.
 *
 *  Rules after the TSR of the DDV (Stand 21.02.2026): following suit 5.2.2 and 5.2.3, the trick 5.3.3, the special
 *  points (Doppelkopf, Fuchs, Karlchen) 7.2.3, which are counted in normal games only.
 *
 *  @author DokoCount
 */
#include "trainer_core/Explain.h"

#include "doko_core/Bot.h"

#include <algorithm>
#include <cmath>

namespace trainer::detail
{

using doko::Card;

namespace
{

const Card Fox      = { doko::SuitE::DIAMONDS, doko::RankE::ACE }; ///< Karo-Ass
const Card ClubJack = { doko::SuitE::CLUBS, doko::RankE::JACK };   ///< Karlchen

} // namespace

SidesT trueSides( const doko::Game &game )
{
    const int seat = game.toPlay();
    SidesT    s;
    for ( int p = 0; p < doko::PlayerCount; ++p )
        s[ p ] = game.partyOf( p ) == game.partyOf( seat ) ? 1 : 0;
    return s;
}

SidesT knownSides( const doko::Game &game )
{
    const int             seat = game.toPlay();
    const doko::PartyView view( game, seat );
    SidesT                s;
    for ( int p = 0; p < doko::PlayerCount; ++p )
        s[ p ] = p == seat || view.isPartner( p ) ? 1 : view.isOpponent( p ) ? 0 : -1;
    return s;
}

std::vector<Card> distinctLegal( const doko::Game &game )
{
    std::vector<Card> out;
    for ( const Card &c : game.legal() )
        if ( std::find( out.begin(), out.end(), c ) == out.end() )
            out.push_back( c );
    return out;
}

std::array<int, 4> shownVoids( const doko::Game &game )
{
    std::array<int, 4> v    = {};
    auto               look = [&]( const doko::TrickT &t )
    {
        if ( t.m_played == 0 )
            return;
        const int led = doko::followGroup( t.m_cards[ 0 ], game.type() );
        for ( int i = 1; i < t.m_played; ++i )
            if ( doko::followGroup( t.m_cards[ i ], game.type() ) != led )
                v[ t.playerAt( i ) ] |= 1 << led;
    };
    for ( const doko::TrickT &t : game.tricks() )
        look( t );
    look( game.current() );
    return v;
}

int trickLeader( const doko::Game &game, Card &best )
{
    const doko::TrickT &t   = game.current();
    int                 pos = 0;
    for ( int i = 1; i < t.m_played; ++i )
        if ( doko::beats( t.m_cards[ i ], t.m_cards[ pos ], game.type(), game.rules() ) )
            pos = i;
    best = t.m_cards[ pos ];
    return t.playerAt( pos );
}

int timesLed( const doko::Game &game, int group )
{
    int n = 0;
    for ( const doko::TrickT &t : game.tricks() )
        n += doko::followGroup( t.m_cards[ 0 ], game.type() ) == group ? 1 : 0;
    return n;
}

std::string smearPrinciple( const doko::Game &game, const SidesT &sides, Card best, Card next )
{
    Card      top;
    const int ahead = trickLeader( game, top );
    if ( sides[ ahead ] < 0 )
        return "why.s1.other"; // whose the trick is, is not known yet
    const bool              ours  = sides[ ahead ] == 1;
    const bool              last  = game.current().m_played == doko::PlayerCount - 1;
    const bool              takes = doko::beats( best, top, game.type(), game.rules() );
    const std::vector<Card> legal = distinctLegal( game );
    int                     least = 99, most = 0;
    for ( const Card &c : legal )
    {
        least = std::min( least, doko::points( c ) );
        most  = std::max( most, doko::points( c ) );
    }
    // A Doppelkopf (TSR 7.2.3: a trick of 40 Augen or more) that only this card makes, the trick ours at the end.
    if ( last && ( takes || ours ) && game.current().points() + doko::points( best ) >= 40 &&
         game.current().points() + least < 40 )
        return "why.s1.doppelkopf";
    if ( takes )
    {
        // The lowest card that takes it, or a higher one than needed?
        bool lowest = true;
        bool jack   = false; // the lower one is the Kreuz-Bube (kept for Karlchen)
        for ( const Card &c : legal )
            if ( c != best && doko::beats( c, top, game.type(), game.rules() ) &&
                 doko::beats( best, c, game.type(), game.rules() ) )
            {
                lowest = false;
                jack   = jack || c == ClubJack;
            }
        if ( best == Fox )
            return "why.s1.fox_home";
        if ( ours )
            return !last ? "why.s1.secure" : doko::points( best ) >= 10 ? "why.s1.smear" : "why.s1.other";
        if ( lowest )
            return "why.s1.just";
        if ( last )
            return jack ? "why.s1.karlchen" : "why.s1.other";
        return "why.s1.high";
    }
    if ( ours )
    {
        if ( best == Fox )
            return "why.s1.fox_home";
        // Schmieren or sparen, where both a full card and a small one could be played.
        if ( doko::points( best ) >= 10 && least < 10 )
            return last ? "why.s1.smear" : "why.s1.smear_early";
        if ( doko::points( best ) < 10 && most >= 10 )
        {
            // Sparen with the trick safe: only when the full card kept is a higher trump (it makes a trick later).
            const bool higher = doko::points( next ) >= 10 && doko::isTrump( next, game.type() ) &&
                                doko::strength( next, game.type() ) > doko::strength( best, game.type() );
            return !last ? "why.s1.save" : higher ? "why.s1.spare" : "why.s1.other";
        }
        return "why.s1.other";
    }
    // The trick goes to the others: a Lusche, keep the Fuchs, or keep a high trump and let a small full card go.
    if ( best == Fox )
        return "why.s1.other"; // the Fuchs given away because it is lost anyway: true, but not this lesson
    if ( next == Fox )
        return "why.s1.fox_keep";
    if ( doko::points( best ) <= least )
        return doko::points( best ) < 10 && most >= 10 ? "why.s1.lusche" : "why.s1.other";
    if ( doko::isTrump( next, game.type() ) && doko::points( next ) < doko::points( best ) &&
         doko::strength( next, game.type() ) > doko::strength( best, game.type() ) )
        return "why.s1.keep_trump";
    return "why.s1.other";
}

std::string leadPrinciple( const doko::Game &game, const SidesT &sides, Card best, Card next )
{
    const int                seat  = game.toPlay();
    const int                group = doko::followGroup( best, game.type() );
    const std::array<int, 4> voids = shownVoids( game );
    int                      mate  = -1;
    for ( int p = 0; p < doko::PlayerCount; ++p )
        if ( p != seat && sides[ p ] == 1 )
            mate = p;
    auto opponentOut = [&]( int g )
    {
        for ( int p = 0; p < doko::PlayerCount; ++p )
            if ( sides[ p ] == 0 && ( ( voids[ p ] >> g ) & 1 ) )
                return true;
        return false;
    };
    // A full plain card was the tempting wrong lead, but an opponent is out of its suit: he trumps it.
    const int nextGroup = doko::followGroup( next, game.type() );
    if ( nextGroup != doko::TrumpGroup && doko::points( next ) >= 10 && opponentOut( nextGroup ) &&
         doko::points( best ) < 10 )
        return "why.s4.no_full";
    if ( group == doko::TrumpGroup )
    {
        if ( best == Fox )
            return "why.s4.other"; // the Fuchs led: not this lesson
        if ( nextGroup != doko::TrumpGroup )
            return "why.s4.trump";
        if ( next == Fox )
            return "why.s4.no_fox"; // a small trump, not the Fuchs: led, it is easily caught

        // Trump against trump: a small one to draw, the higher one kept for later.
        return doko::strength( next, game.type() ) > doko::strength( best, game.type() ) ? "why.s4.trump_low"
                                                                                         : "why.s4.other";
    }
    // An ace only where it is likely to go through (doko::runChance: half the time or more).
    if ( best.m_rank == doko::RankE::ACE && !opponentOut( group ) &&
         doko::runChance( game, seat, best.m_suit ) >= 0.5 )
        return timesLed( game, group ) == 0 ? "why.s4.ace" : "why.s4.ace_again";
    if ( mate >= 0 && ( ( voids[ mate ] >> group ) & 1 ) && doko::points( best ) < 10 )
        return "why.s4.partner_void";
    return "why.s4.other";
}

std::string discardPrinciple( const doko::Game &game, const SidesT &sides, Card best, Card next )
{
    if ( doko::isTrump( best, game.type() ) )
        return "why.s6.other";
    Card      top;
    const int ahead = trickLeader( game, top );
    if ( sides[ ahead ] < 0 )
        return "why.s6.other"; // whose the trick is, is not known yet
    const bool ours = sides[ ahead ] == 1;
    const bool last = game.current().m_played == doko::PlayerCount - 1;
    if ( ours && doko::points( best ) >= 10 && doko::points( next ) < 10 )
        return last ? "why.s6.smear" : "why.s6.smear_early";
    if ( doko::isTrump( next, game.type() ) && ours )
        return "why.s6.no_trump"; // the trick is the partner's already: no need to trump it
    if ( doko::points( best ) >= 10 )
        return "why.s6.other";
    // The last card of its suit in the hand: the player becomes free in it and may trump it later.
    int left = 0;
    for ( const Card &c : game.hand( game.toPlay() ) )
        left += doko::followGroup( c, game.type() ) == doko::followGroup( best, game.type() ) ? 1 : 0;
    if ( next.m_rank == doko::RankE::ACE && !doko::isTrump( next, game.type() ) )
        return "why.s6.keep_ace";
    if ( left == 1 && timesLed( game, doko::followGroup( best, game.type() ) ) < 2 )
        return "why.s6.void";
    if ( !ours && doko::points( next ) >= 10 && !doko::isTrump( next, game.type() ) )
        return "why.s6.lusche";
    if ( doko::isTrump( next, game.type() ) && !ours )
        return "why.s6.no_trump_theirs";
    return "why.s6.other";
}

std::string soloPrinciple( const doko::Game &game, Card best, Card next )
{
    const int               soloist = game.declarer();
    const std::vector<Card> legal   = distinctLegal( game );
    int                     least = 99, most = 0;
    for ( const Card &c : legal )
    {
        least = std::min( least, doko::points( c ) );
        most  = std::max( most, doko::points( c ) );
    }
    if ( game.current().m_played == 0 )
    {
        // On lead: plain cards, not trumps; an ace while the soloist still has the suit; small cards where he has none.
        if ( doko::isTrump( best, game.type() ) )
            return "why.s5.other";
        const int  group = doko::followGroup( best, game.type() );
        const bool out   = ( ( shownVoids( game )[ soloist ] >> group ) & 1 ) != 0;
        if ( best.m_rank == doko::RankE::ACE && !out )
            return "why.s5.ace";
        if ( out && doko::points( best ) < 10 )
            return "why.s5.make_trump";
        return doko::isTrump( next, game.type() ) ? "why.s5.lead_plain" : "why.s5.other";
    }
    Card       top;
    const int  ahead  = trickLeader( game, top );
    const bool takes  = doko::beats( best, top, game.type(), game.rules() );
    const int  spos   = ( soloist - game.current().m_leader + doko::PlayerCount ) % doko::PlayerCount;
    const bool played = spos < game.current().m_played; // the soloist's card is in the trick
    if ( ahead != soloist )
    {
        if ( takes )
            return "why.s5.other";
        if ( played && doko::points( best ) >= 10 && least < 10 )
            return "why.s5.smear";
        if ( !played && doko::points( best ) < 10 && most >= 10 )
            return "why.s5.save";
        return "why.s5.other";
    }
    if ( takes )
        return "why.s5.take";
    return doko::points( best ) <= least && doko::points( best ) < 10 && most >= 10 ? "why.s5.lusche" : "why.s5.other";
}

} // namespace trainer::detail

namespace trainer
{

namespace
{

constexpr double TipEqual   = 3.0;  ///< utility: cards this close to the best count as alike (the lessons' SmearEqual)
constexpr double TipClear   = 8.0;  ///< utility: the least lead over the next card for a principle to be named
constexpr double TipLeadMin = 0.05; ///< game points: a smaller lead over the second card is not shown

/** @brief Whether a principle's key names nothing (it ends in ".other").
 *  @param[in] key the key
 *  @return true for the lessons' "other" keys
 */
bool isOther( const std::string &key )
{
    return key.size() >= 6 && key.compare( key.size() - 6, 6, ".other" ) == 0;
}

/** @brief Whether a principle is about a special point (TSR 7.2.3: Fuchs, Doppelkopf, Karlchen).
 *  @param[in] key the key
 *  @return true for those keys
 */
bool isSpecial( const std::string &key )
{
    return key.find( "fox" ) != std::string::npos || key.find( "doppelkopf" ) != std::string::npos ||
           key.find( "karlchen" ) != std::string::npos;
}

/** @brief The principle of the lessons that explains a card against another at a moment: against a solo after S5, a
 *         lead after S4, a discard after S6 (else, and where S6 names nothing, adding to a trick after S1).
 *  @param[in] game the game; the player is the one to play
 *  @param[in] seat the player
 *  @param[in] sides the parties as the player knows them
 *  @param[in] card the card to explain
 *  @param[in] next the card it is compared with
 *  @return the key ("why.s1.smear" ...), empty when no principle explains it or it is about a special point that
 *          does not count (a solo, the setting off, a Karo-Ass among Schweine)
 */
std::string principleFor( const doko::Game &game, int seat, const detail::SidesT &sides, doko::Card card,
                          doko::Card next )
{
    const doko::TrickT &trick = game.current();
    const bool          solo  = game.contract() == doko::ContractE::SOLO;
    bool                has   = false; // the player can follow the group led
    for ( const doko::Card &c : game.hand( seat ) )
        has = has || ( trick.m_played > 0 &&
                       doko::followGroup( c, game.type() ) == doko::followGroup( trick.m_cards[ 0 ], game.type() ) );
    std::string key;
    if ( solo && game.declarer() != seat )
        key = detail::soloPrinciple( game, card, next );
    else if ( trick.m_played == 0 )
        key = detail::leadPrinciple( game, sides, card, next );
    else
    {
        if ( !has )
            key = detail::discardPrinciple( game, sides, card, next );
        if ( has || isOther( key ) )
            key = detail::smearPrinciple( game, sides, card, next );
    }
    // The special points count in normal games only (not in a solo, and TSR 7.2.4 not in a stille Hochzeit), with the
    // setting on, and a Karo-Ass among Schweine is none.
    const bool noSpecials = solo || game.contract() == doko::ContractE::SILENT_WEDDING;
    if ( isOther( key ) ||
         ( isSpecial( key ) && ( noSpecials || !game.rules().m_specialPoints || game.swinesSeat() == seat ) ) )
        return std::string();
    return key;
}

/** @brief Whether a principle really tells the best card from the one played: "schmieren" only against a card that
 *         is no full one, "sparen" and "Lusche" only against a full one, "Karlchen" only against the Kreuz-Bube.
 *  @param[in] key the principle's key ("why.s1.smear" ...)
 *  @param[in] played the card played instead
 *  @return true when the principle explains the difference
 */
bool fitsPlayed( const std::string &key, doko::Card played )
{
    auto ends = [&]( const char *tail )
    {
        const std::string t = tail;
        return key.size() >= t.size() && key.compare( key.size() - t.size(), t.size(), t ) == 0;
    };
    const bool full = doko::points( played ) >= 10;
    if ( ends( ".smear" ) || ends( ".smear_early" ) )
        return !full;
    if ( ends( ".save" ) || ends( ".spare" ) || ends( ".lusche" ) )
        return full;
    if ( ends( ".karlchen" ) )
        return played == doko::Card{ doko::SuitE::CLUBS, doko::RankE::JACK };
    return true;
}

} // namespace

ExplainT explainChoice( const doko::Game &game, int seat, const std::vector<doko::CardValueT> &values )
{
    ExplainT e;
    e.m_key = "tip.why.none";
    if ( values.empty() )
        return e;
    e.m_best = values.front().m_card;
    e.m_next = e.m_best;
    e.m_suit = static_cast<int>( e.m_best.m_suit );
    if ( values.size() == 1 )
    {
        e.m_key = "tip.why.only";
        return e;
    }
    // Compared with the best of the clearly worse cards, as the lessons do; all alike: nothing to explain.
    size_t right = 1;
    while ( right < values.size() && values[ right ].m_value >= values.front().m_value - TipEqual )
        ++right;
    const double lead = values.front().m_score - values[ 1 ].m_score;
    e.m_lead          = lead >= TipLeadMin ? lead : -1.0;
    e.m_second        = values[ 1 ].m_card;
    if ( right == values.size() )
    {
        e.m_next = values[ 1 ].m_card;
        e.m_key  = "tip.why.equal";
        e.m_lead = -1.0;
        return e;
    }
    e.m_next = values[ right ].m_card;

    const detail::SidesT sides = detail::knownSides( game );
    // The principle that explains a card against the next one, empty when none does.
    auto principle = [&]( doko::Card card ) { return principleFor( game, seat, sides, card, e.m_next ); };
    // Only a clear lead over the next card is explained (the evaluation has few deals), and only when every card as
    // good as the best has the same reason (else the reason is not what makes the best card good).
    if ( values.front().m_value - values[ right ].m_value < TipClear )
        return e;
    const std::string key = principle( e.m_best );
    if ( key.empty() )
        return e;
    for ( size_t k = 1; k < right; ++k )
    {
        const std::string other = principle( values[ k ].m_card );
        if ( !other.empty() && other != key )
            return e;
    }
    if ( key.find( ".ace" ) != std::string::npos && !doko::isTrump( e.m_best, game.type() ) )
        e.m_percent = static_cast<int>( std::lround( 100.0 * doko::runChance( game, seat, e.m_best.m_suit ) ) );
    e.m_key = "tip." + key; // "why.s1.smear" becomes "tip.why.s1.smear"
    return e;
}

ExplainT explainMistake( const doko::Game &game, int seat, const std::vector<doko::CardValueT> &values,
                         doko::Card played )
{
    ExplainT e;
    e.m_key = "tip.why.none";
    if ( values.empty() )
        return e;
    e.m_best   = values.front().m_card;
    e.m_next   = played;
    e.m_second = played;
    e.m_suit   = static_cast<int>( e.m_best.m_suit );
    const auto chosen =
        std::find_if( values.begin(), values.end(), [&]( const doko::CardValueT &v ) { return v.m_card == played; } );
    if ( chosen == values.end() || played == e.m_best )
        return e;
    e.m_lead                   = values.front().m_score - chosen->m_score;
    const detail::SidesT sides = detail::knownSides( game );
    const std::string    key   = principleFor( game, seat, sides, e.m_best, played );
    if ( key.empty() || !fitsPlayed( key, played ) )
        return e;
    // Every card as good as the best must have the same reason, else the reason is not what makes it good.
    for ( size_t k = 1; k < values.size() && values[ k ].m_value >= values.front().m_value - TipEqual; ++k )
    {
        if ( values[ k ].m_card == played )
            continue;
        const std::string other = principleFor( game, seat, sides, values[ k ].m_card, played );
        if ( !other.empty() && other != key )
            return e;
    }
    if ( key.find( ".ace" ) != std::string::npos && !doko::isTrump( e.m_best, game.type() ) )
        e.m_percent = static_cast<int>( std::lround( 100.0 * doko::runChance( game, seat, e.m_best.m_suit ) ) );
    e.m_key = "tip." + key;
    return e;
}

} // namespace trainer
