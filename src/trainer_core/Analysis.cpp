/** @file Analysis.cpp
 *  @brief The review of a played game.
 *  @author DokoCount
 */
#include "trainer_core/Analysis.h"

#include "doko_core/Bot.h"
#include "doko_core/Strong.h"

#include <algorithm>
#include <array>
#include <utility>

namespace trainer
{

namespace
{

constexpr double MarkLoss     = 0.1; ///< a card that costs at least this many game points on average is marked
constexpr int    CheckSamples = 300; ///< a card that seems to cost is checked again with this many deals
constexpr double Utility      = 40.0; ///< the strong bot's utility per game point (see Strong.cpp)

/** @brief Whether a player has shown that he holds no card of a suit (he did not follow it).
 *  @param[in] game the game so far
 *  @param[in] player the player
 *  @param[in] group the suit, a doko::followGroup() below doko::TrumpGroup
 *  @return true when he did not follow it in a finished trick
 */
bool shownVoid( const doko::Game &game, int player, int group )
{
    for ( const doko::TrickT &t : game.tricks() )
    {
        if ( doko::followGroup( t.m_cards[ 0 ], game.type() ) != group )
            continue;
        for ( int i = 1; i < doko::PlayerCount; ++i )
            if ( t.playerAt( i ) == player && doko::followGroup( t.m_cards[ i ], game.type() ) != group )
                return true;
    }
    return false;
}

/** @brief A simple reason for a costly card, read from the trick it fell in.
 *  @param[in] before the game just before the card
 *  @param[in] after the game with the trick finished (or as far as it went)
 *  @param[in] seat the player
 *  @param[in] card the card he played
 *  @return a text key, or empty
 */
std::string reasonFor( const doko::Game &before, const doko::Game &after, int seat, doko::Card card )
{
    const doko::PartyView view( before, seat );
    const doko::TrickT   &trick = before.current();
    const int             trickIndex = before.trickIndex();
    if ( trickIndex >= static_cast<int>( after.tricks().size() ) )
        return {};
    const doko::TrickT &done   = after.tricks()[ trickIndex ];
    const bool          lost   = after.partyOf( done.m_winner ) != before.partyOf( seat );
    const doko::Card    fox    = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
    if ( card == fox && lost )
        return "review.fox";
    const bool last = trick.m_played == doko::PlayerCount - 1;
    // A full card led into a suit an opponent has shown he holds no more of: he trumps it.
    const int group = doko::followGroup( card, before.type() );
    if ( trick.m_played == 0 && group != doko::TrumpGroup && doko::points( card ) >= 10 )
        for ( int p = 0; p < doko::PlayerCount; ++p )
            if ( p != seat && view.isOpponent( p ) && shownVoid( before, p, group ) )
                return "review.void_lead";
    if ( trick.m_played > 0 )
    {
        int best = 0;
        for ( int i = 1; i < trick.m_played; ++i )
            if ( doko::beats( trick.m_cards[ i ], trick.m_cards[ best ], before.type(), before.rules() ) )
                best = i;
        const int  holder        = trick.playerAt( best );
        const bool partnerHolds  = view.isPartner( holder ) && holder != seat;
        const bool cardTakes     = doko::beats( card, trick.m_cards[ best ], before.type(), before.rules() );
        if ( last && partnerHolds && cardTakes )
            return "review.over_partner";
        if ( last && partnerHolds && doko::points( card ) < 10 )
        {
            for ( const doko::Card &c : before.legal() )
                if ( doko::points( c ) >= 10 && !doko::beats( c, trick.m_cards[ best ], before.type(), before.rules() ) )
                    return "review.no_smear";
        }
        if ( last && view.isOpponent( holder ) && !cardTakes && trick.points() + doko::points( card ) >= 20 )
            for ( const doko::Card &c : before.legal() )
                if ( doko::beats( c, trick.m_cards[ best ], before.type(), before.rules() ) )
                    return "review.left_trick";
        if ( !last && lost && doko::points( card ) >= 10 && !view.isPartner( holder ) )
            return "review.gift";
    }
    return {};
}

/** @brief The game of a finished one as it was dealt, before any card.
 *  @param[in] game the finished game
 *  @return the game at its start
 */
doko::Game startOf( const doko::Game &game )
{
    const std::array<std::vector<doko::Card>, doko::PlayerCount> hands = { game.dealt( 0 ), game.dealt( 1 ),
                                                                           game.dealt( 2 ), game.dealt( 3 ) };
    const int leader = game.tricks().empty() ? 0 : game.tricks()[ 0 ].m_leader;
    const doko::Card queen = { doko::SuitE::CLUBS, doko::RankE::QUEEN };
    const bool bride = game.declarer() >= 0 &&
                       std::count( hands[ game.declarer() ].begin(), hands[ game.declarer() ].end(), queen ) == 2;
    return game.contract() == doko::ContractE::SOLO && !bride
               ? doko::Game::solo( game.rules(), hands, leader, game.declarer(), game.type() )
               : doko::Game( game.rules(), hands, leader, game.contract() == doko::ContractE::SILENT_WEDDING );
}

/** @brief Makes the announcements of a finished game that were made at the replay's moment.
 *  @param[in] game the finished game
 *  @param[in,out] replay the game played again
 *  @param[in,out] event the next announcement of game to make
 */
void applyCalls( const doko::Game &game, doko::Game &replay, size_t &event )
{
    const auto &events = game.callEvents();
    while ( event < events.size() && events[ event ].m_trick == replay.trickIndex() &&
            static_cast<int>( replay.hand( events[ event ].m_player ).size() ) == events[ event ].m_cardsInHand )
    {
        const doko::CallEventT &e = events[ event++ ];
        replay.call( e.m_player, e.m_level );
    }
}

} // namespace

bool hasPrinciple( const ExplainT &why )
{
    return !profileCategory( why.m_key ).empty();
}

std::string profileCategory( const std::string &key )
{
    // The principles of S1, S4, S5 and S6 (Explain.cpp) under the kinds of mistake the profile adds up.
    static const std::array<std::pair<const char *, const char *>, 34> Table = { {
        { "s1.smear", "review.no_smear" },
        { "s1.smear_early", "review.no_smear" },
        { "s5.smear", "review.no_smear" },
        { "s6.smear", "review.no_smear" },
        { "s6.smear_early", "review.no_smear" },
        { "s1.save", "review.gift" },
        { "s1.lusche", "review.gift" },
        { "s5.save", "review.gift" },
        { "s5.lusche", "review.gift" },
        { "s6.lusche", "review.gift" },
        { "s1.fox_keep", "review.fox" },
        { "s1.fox_home", "review.fox" },
        { "s4.no_fox", "review.fox" },
        { "s1.spare", "review.high_trump" },
        { "s1.keep_trump", "review.high_trump" },
        { "s4.trump_low", "review.high_trump" },
        { "s6.no_trump_theirs", "review.high_trump" },
        { "s1.just", "review.take" },
        { "s1.high", "review.take" },
        { "s1.secure", "review.take" },
        { "s5.take", "review.take" },
        { "s1.doppelkopf", "review.special" },
        { "s1.karlchen", "review.special" },
        { "s4.ace", "review.ace" },
        { "s4.ace_again", "review.ace" },
        { "s5.ace", "review.ace" },
        { "s4.trump", "review.lead" },
        { "s4.partner_void", "review.lead" },
        { "s5.make_trump", "review.lead" },
        { "s5.lead_plain", "review.lead" },
        { "s4.no_full", "review.void_lead" },
        { "s6.no_trump", "review.over_partner" },
        { "s6.void", "review.discard" },
        { "s6.keep_ace", "review.discard" },
    } };
    const std::string prefix = "tip.why.";
    if ( key.rfind( prefix, 0 ) != 0 )
        return {};
    const std::string principle = key.substr( prefix.size() );
    for ( const auto &[ name, category ] : Table )
        if ( principle == name )
            return category;
    return {};
}

doko::Game gameAt( const doko::Game &game, int cards )
{
    doko::Game replay = startOf( game );
    size_t     event  = 0;
    int        played = 0;
    for ( const doko::TrickT &t : game.tricks() )
        for ( int i = 0; i < doko::PlayerCount; ++i )
        {
            applyCalls( game, replay, event );
            if ( played++ == cards )
                return replay;
            replay.play( t.m_cards[ i ] );
        }
    applyCalls( game, replay, event );
    return replay;
}

GameReviewT reviewGame( const doko::Game &game, int seat, int samples, std::uint64_t seed )
{
    GameReviewT review;
    // Replay the game card by card from the deal; judge each of the player's choices.
    doko::Game    replay = startOf( game );
    size_t        event  = 0;
    std::uint64_t moment = seed;
    for ( const doko::TrickT &t : game.tricks() )
        for ( int i = 0; i < doko::PlayerCount; ++i )
        {
            applyCalls( game, replay, event );
            const doko::Card card = t.m_cards[ i ];
            if ( replay.toPlay() == seat )
            {
                std::vector<doko::CardValueT> values = doko::evaluateCards( replay, samples, ++moment );
                if ( values.size() > 1 )
                {
                    ++review.m_decisions;
                    auto chosen = std::find_if( values.begin(), values.end(),
                                                      [&]( const doko::CardValueT &v ) { return v.m_card == card; } );
                    // A card that seems to cost is checked again with many more deals, so that only what holds is shown.
                    if ( chosen != values.end() && ( values.front().m_value - chosen->m_value ) / Utility >= MarkLoss )
                    {
                        values = doko::evaluateCards( replay, CheckSamples, ++moment );
                        chosen = std::find_if( values.begin(), values.end(),
                                               [&]( const doko::CardValueT &v ) { return v.m_card == card; } );
                    }
                    if ( chosen != values.end() )
                    {
                        const double loss = ( values.front().m_value - chosen->m_value ) / Utility;
                        if ( loss >= MarkLoss )
                        {
                            doko::Game after = replay;
                            after.play( card );
                            // Finish the trick as it was played, for the reason.
                            for ( int k = i + 1; k < doko::PlayerCount; ++k )
                                after.play( t.m_cards[ k ] );
                            ReviewMoveT m;
                            m.m_trick  = replay.trickIndex();
                            m.m_card   = m.m_trick * doko::PlayerCount + i;
                            m.m_played = card;
                            m.m_best   = values.front().m_card;
                            for ( size_t k = 1; k < values.size(); ++k )
                                if ( values[ k ].m_card != card && values[ k ].m_card != m.m_best &&
                                     ( values.front().m_value - values[ k ].m_value ) / Utility < SameValue &&
                                     std::find( m.m_alsoGood.begin(), m.m_alsoGood.end(), values[ k ].m_card ) ==
                                         m.m_alsoGood.end() )
                                    m.m_alsoGood.push_back( values[ k ].m_card );
                            m.m_loss   = loss;
                            m.m_augen  = values.front().m_points - chosen->m_points;
                            // Why the better card was better, from what he could know; the kind of mistake for the
                            // profile comes from that principle, else from how the trick went.
                            m.m_why    = explainMistake( replay, seat, values, card );
                            m.m_reason = profileCategory( m.m_why.m_key );
                            if ( m.m_reason.empty() )
                                m.m_reason = reasonFor( replay, after, seat, card );
                            m.m_before.assign( t.m_cards.begin(), t.m_cards.begin() + i );
                            review.m_moves.push_back( m );
                            review.m_total += loss;
                        }
                    }
                }
            }
            replay.play( card );
        }
    std::stable_sort( review.m_moves.begin(), review.m_moves.end(),
                      []( const ReviewMoveT &a, const ReviewMoveT &b ) { return a.m_loss > b.m_loss; } );
    return review;
}

PlayedT explainPlayed( const doko::Game &game, int card, int samples, std::uint64_t seed )
{
    const doko::Game at = gameAt( game, card );
    PlayedT          p;
    p.m_seat   = at.toPlay();
    p.m_played = game.tricks()[ card / doko::PlayerCount ].m_cards[ card % doko::PlayerCount ];
    p.m_best   = p.m_played;
    if ( detail::distinctLegal( at ).size() < 2 )
        return p;
    std::vector<doko::CardValueT> values = doko::evaluateCards( at, samples, seed );
    auto                          find   = [&]()
    {
        return std::find_if( values.begin(), values.end(),
                             [&]( const doko::CardValueT &v ) { return v.m_card == p.m_played; } );
    };
    auto chosen = find();
    if ( ( values.front().m_value - chosen->m_value ) / Utility >= SameValue )
    {
        values = doko::evaluateCards( at, std::max( samples, CheckSamples ), seed + 1 );
        chosen = find();
    }
    const double loss = ( values.front().m_value - chosen->m_value ) / Utility;
    p.m_best          = values.front().m_card;
    p.m_kind          = chosen == values.begin() ? PlayedE::BEST : loss < SameValue ? PlayedE::SAME : PlayedE::WORSE;
    if ( p.m_kind == PlayedE::WORSE )
    {
        p.m_loss = loss;
        p.m_why  = explainMistake( at, p.m_seat, values, p.m_played );
        return p;
    }
    // As good as the best: the principle behind the card itself.
    std::rotate( values.begin(), chosen, chosen + 1 );
    p.m_why = explainChoice( at, p.m_seat, values );
    return p;
}

} // namespace trainer
