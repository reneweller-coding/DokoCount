/** @file LessonsPlay.cpp
 *  @brief The course „Spielführung“ S1 to S3 (PLAN 10 and 13): which card to add to a running trick (schmieren oder
 *         sparen), the right card in the last tricks (Endspiel), and whether a hand is worth a solo, and which.
 *
 *  The truth comes from the strong bot's tools (doko_core/Strong): S1 from doko::evaluateCards (the unseen cards
 *  dealt many times, each card played out), S2 from the exact endgame solver doko::solveEndgameScore (all hands
 *  open, or averaged over the deals of the unseen cards that fit), S3 from doko::rollout and doko::rolloutSolo as in
 *  doko::bestSolo. Only clear positions are asked: the right card or answer must be ahead of the next by the rung's
 *  margin. A quick look with few deals sorts out unclear positions first (as B8 does).
 *
 *  Rules after the TSR of the DDV (Stand 21.02.2026): following suit 5.2.2 and 5.2.3, the trick 5.3.3, the game
 *  points and special points (Doppelkopf, Fuchs, Karlchen) 7.2.2 and 7.2.3, solos 2.3.5 to 2.3.7 and 7.2.4, the
 *  lead in a Lustsolo 4.3.1 (the left neighbour of the dealer; here the player himself).
 *
 *  @author DokoCount
 */
#include "trainer_core/Generators.h"

#include "doko_core/Rollout.h"
#include "doko_core/Strong.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <thread>

namespace trainer::detail
{

using doko::Card;

namespace
{

constexpr int    SmearLook      = 40;  ///< S1: deals for the quick look
constexpr int    SmearFull      = 300; ///< S1: deals for the answer
constexpr double SmearEqual     = 3.0; ///< S1: cards this close to the best (utility) count as right too
constexpr double SmearLookSlack = 4.0; ///< S1: the quick look may miss the margin by this much
constexpr int    SmearGames     = 40;  ///< S1: bot games looked at; then the clearest moment is taken
constexpr int    SmearChoices   = 4;   ///< S1: at most this many cards to choose from
constexpr int    SmearMinFull   = 180; ///< S1, S4, S5: the fewest deals for the answer when many cards are judged
constexpr int    SmearExact     = 2;   ///< S1: the last tricks solved exactly in each deal (the bot: 3; slower)

constexpr int    EndGames       = 400;  ///< S2: bot games looked at for an open position
constexpr int    EndLook        = 12;   ///< S2 hidden: deals for the quick look
constexpr int    EndFull        = 60;   ///< S2 hidden: deals for the answer
constexpr double EndEqual       = 0.1;  ///< S2 hidden: game points this close to the best count as right too
constexpr double EndLookSlack   = 0.15; ///< S2 hidden: the quick look may miss the margin by this much
constexpr int    EndHiddenTries = 6;    ///< S2 hidden: positions judged in full at most

constexpr int    SoloLook       = 24;  ///< S3: deals per game kind for the quick look
constexpr int    SoloFull       = 120; ///< S3: deals per game kind for the answer
constexpr double SoloLookSlack  = 0.3; ///< S3: the quick look may miss the margin by this much
constexpr int    SoloTries      = 16;  ///< S3: hands looked at; then the clearest one is taken
constexpr double SoloPlainShare = 0.4; ///< S3: share of hands drawn at random (most of them: no solo)

const Card Fox      = { doko::SuitE::DIAMONDS, doko::RankE::ACE }; ///< Karo-Ass
const Card ClubJack = { doko::SuitE::CLUBS, doko::RankE::JACK };   ///< Karlchen

/** @brief A number with one decimal and its sign, "+1,5", "-0,3" or "0,0".
 *  @param[in] value the number
 *  @return the text
 */
std::string signedText( double value )
{
    const long  tenths = std::lround( value * 10.0 );
    std::string s      = std::to_string( std::labs( tenths ) / 10 ) + "," + std::to_string( std::labs( tenths ) % 10 );
    return tenths > 0 ? "+" + s : tenths < 0 ? "-" + s : s;
}

/** @brief A card as an argument of a text.
 *  @param[in] card the card
 *  @return "card." and its code
 */
std::string cardArg( Card card )
{
    return "card." + doko::code( card );
}

/** @brief The game at a moment of a finished game: the tricks before, the announcements made by then and the first
 *         cards of the running trick.
 *  @param[in] game the finished game
 *  @param[in] trick the running trick, 0 for the first
 *  @param[in] cards the cards of it already played
 *  @return the game at that moment
 */
doko::Game replayTo( const doko::Game &game, int trick, int cards )
{
    doko::Game  copy   = replayPrefix( game, trick );
    const auto &events = game.callEvents();
    size_t      event  = 0;
    while ( event < events.size() && events[ event ].m_trick < trick )
        ++event;
    const doko::TrickT &t = game.tricks()[ trick ];
    for ( int i = 0; i < cards; ++i )
    {
        while ( event < events.size() && events[ event ].m_trick == trick &&
                static_cast<int>( copy.hand( events[ event ].m_player ).size() ) == events[ event ].m_cardsInHand )
        {
            copy.call( events[ event ].m_player, events[ event ].m_level );
            ++event;
        }
        copy.play( t.m_cards[ i ] );
    }
    return copy;
}

/** @brief The different cards the player to play may play.
 *  @param[in] game the game
 *  @return each allowed card once
 */
std::vector<Card> distinctLegal( const doko::Game &game )
{
    std::vector<Card> out;
    for ( const Card &c : game.legal() )
        if ( std::find( out.begin(), out.end(), c ) == out.end() )
            out.push_back( c );
    return out;
}

/** @brief Sorts cards as the hand is sorted on the screen: trumps first, the highest first, then the plain suits.
 *  @param[in,out] cards the cards
 *  @param[in] game the game (its trumps)
 */
void sortForShow( std::vector<Card> &cards, const doko::Game &game )
{
    auto rank = [&]( Card c )
    {
        const int group = doko::followGroup( c, game.type() );
        return ( group == doko::TrumpGroup ? 0 : 1 + group ) * 10000 - doko::strength( c, game.type() );
    };
    std::stable_sort( cards.begin(), cards.end(), [&]( Card a, Card b ) { return rank( a ) < rank( b ); } );
}

/** @brief The groups each player has shown to be out of: he did not follow a lead of them (TSR 5.2.2).
 *  @param[in] game the game so far
 *  @return per seat a bit mask of the groups 0 to 4
 */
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

/** @brief The table as the player sees it: the running trick, the Augen and the announcements, the voids shown.
 *  @param[in] game the game at the moment
 *  @return the view, the hands hidden
 */
TableViewT tableView( const doko::Game &game )
{
    TableViewT v;
    v.m_shown  = true;
    v.m_leader = game.current().m_leader;
    for ( int i = 0; i < game.current().m_played; ++i )
        v.m_trick.push_back( game.current().m_cards[ i ] );
    v.m_voids       = shownVoids( game );
    v.m_points[ 0 ] = game.pointsOf( doko::PartyE::RE );
    v.m_points[ 1 ] = game.pointsOf( doko::PartyE::KONTRA );
    v.m_calls[ 0 ]  = static_cast<int>( game.calls( doko::PartyE::RE ) );
    v.m_calls[ 1 ]  = static_cast<int>( game.calls( doko::PartyE::KONTRA ) );
    v.m_type        = static_cast<int>( game.type() );
    v.m_solo        = game.contract() == doko::ContractE::SOLO ? game.declarer() : -1;
    return v;
}

/** @brief Who leads the running trick so far.
 *  @param[in] game the game, at least one card in the running trick
 *  @param[out] best the card that leads it
 *  @return the seat
 */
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

/** @brief Whether the seat to play knows every player's party (PartyView).
 *  @param[in] game the game
 *  @return true when all parties are known to seat 0
 */
bool partiesKnown( const doko::Game &game )
{
    const doko::PartyView view( game, 0 );
    for ( int p = 1; p < doko::PlayerCount; ++p )
        if ( !view.partyOf( p ).has_value() )
            return false;
    return true;
}

/** @brief The right cards and the margin of a judged position.
 *
 *  Right are the cards within equal of the best; the margin is how far the best wrong card is behind the best.
 */
struct JudgedT
{
    std::vector<Card>   m_cards;         ///< the cards, best first
    std::vector<double> m_value;         ///< their values, the same order
    int                 m_right  = 0;    ///< how many of the first cards are right
    double              m_margin = -1.0; ///< the best's lead over the first wrong card (negative: all right)
};

/** @brief Sorts cards by value and finds the right ones.
 *  @param[in] cards the cards
 *  @param[in] value their values
 *  @param[in] equal the distance to the best within which a card is right too
 *  @return the judgement
 */
JudgedT judge( const std::vector<Card> &cards, const std::vector<double> &value, double equal )
{
    std::vector<size_t> order( cards.size() );
    for ( size_t i = 0; i < order.size(); ++i )
        order[ i ] = i;
    std::stable_sort( order.begin(), order.end(), [&]( size_t a, size_t b ) { return value[ a ] > value[ b ]; } );
    JudgedT j;
    for ( const size_t i : order )
    {
        j.m_cards.push_back( cards[ i ] );
        j.m_value.push_back( value[ i ] );
    }
    while ( j.m_right < static_cast<int>( j.m_value.size() ) && j.m_value[ j.m_right ] >= j.m_value[ 0 ] - equal )
        ++j.m_right;
    if ( j.m_right < static_cast<int>( j.m_value.size() ) )
        j.m_margin = j.m_value[ 0 ] - j.m_value[ j.m_right ];
    return j;
}

/** @brief The question which card to play: the right cards and some wrong ones, sorted as in the hand.
 *  @param[in] j the judgement
 *  @param[in] game the game (for the order)
 *  @param[in] most at most this many cards
 *  @param[in,out] rng random numbers (which wrong cards beyond the best wrong one)
 *  @param[out] choices the cards offered
 *  @return the bit mask of the right ones among them
 */
int offer( const JudgedT &j, const doko::Game &game, int most, doko::Rng &rng, std::vector<Card> &choices )
{
    choices.assign( j.m_cards.begin(), j.m_cards.begin() + j.m_right );
    std::vector<Card> wrong( j.m_cards.begin() + j.m_right, j.m_cards.end() );
    if ( !wrong.empty() )
    {
        choices.push_back( wrong.front() ); // the closest wrong card: the real decision
        wrong.erase( wrong.begin() );
        rng.shuffle( wrong );
        // Then the wrong card with the most Augen (the tempting full card), then the others at random.
        std::stable_sort( wrong.begin(), wrong.end(),
                          []( Card a, Card b ) { return doko::points( a ) > doko::points( b ); } );
        if ( wrong.size() > 1 )
        {
            std::vector<Card> rest( wrong.begin() + 1, wrong.end() );
            rng.shuffle( rest );
            std::copy( rest.begin(), rest.end(), wrong.begin() + 1 );
        }
    }
    for ( const Card &c : wrong )
        if ( static_cast<int>( choices.size() ) < most )
            choices.push_back( c );
    sortForShow( choices, game );
    int mask = 0;
    for ( size_t i = 0; i < choices.size(); ++i )
        if ( std::find( j.m_cards.begin(), j.m_cards.begin() + j.m_right, choices[ i ] ) !=
             j.m_cards.begin() + j.m_right )
            mask |= 1 << i;
    return mask;
}

/** @brief A card question over the cards of the step.
 *  @param[in] after the step whose cards are the choices
 *  @param[in] choices the cards
 *  @param[in] mask the right ones
 *  @param[in] prompt the text key
 *  @return the question
 */
QuestionT cardQuestion( int after, const std::vector<Card> &choices, int mask, const char *prompt )
{
    std::vector<std::string> codes;
    for ( const Card &c : choices )
        codes.push_back( doko::code( c ) );
    int first = 0;
    while ( !( ( mask >> first ) & 1 ) )
        ++first;
    QuestionT q = choiceQuestion( after, codes, first, prompt );
    if ( mask != ( 1 << first ) )
    {
        q.m_grade  = GradeE::SET;
        q.m_answer = mask;
    }
    return q;
}

// --- S1: Schmieren oder sparen -------------------------------------------------------------------------------------

/** @brief A moment of a bot game in which seat 0 adds a card to a running trick.
 *  @param[in] game the finished bot game
 *  @param[in] where 0: seat 0 plays last; 1: someone plays after him; 2: either
 *  @param[in,out] rng random numbers
 *  @param[out] moment the game at that moment
 *  @return false when the game has no such moment (no Schweine, all parties known to seat 0, two cards or more to
 *          choose from)
 */
bool smearMoment( const doko::Game &game, int where, doko::Rng &rng, doko::Game &moment )
{
    if ( game.swinesSeat() >= 0 )
        return false; // Schweine change what the Füchse are worth: not in this lesson
    std::vector<int> tricks;
    for ( int k = 1; k + 2 < static_cast<int>( game.tricks().size() ); ++k ) // three cards or more in the hand
        tricks.push_back( k );
    rng.shuffle( tricks );
    for ( const int k : tricks )
    {
        const doko::TrickT &t   = game.tricks()[ k ];
        const int           pos = ( doko::PlayerCount - t.m_leader ) % doko::PlayerCount; // seat 0's place in it
        if ( pos == 0 || ( where == 0 && pos != 3 ) || ( where == 1 && pos == 3 ) )
            continue;
        doko::Game g = replayTo( game, k, pos );
        if ( distinctLegal( g ).size() < 2 || !partiesKnown( g ) )
            continue;
        moment = g;
        return true;
    }
    return false;
}

/** @brief Judges the cards of seat 0 with the strong bot's evaluation.
 *  @param[in] game the moment
 *  @param[in] samples the deals
 *  @param[in] seed the random numbers
 *  @param[out] values the evaluation, best first
 *  @return the judgement on the utility (game points times 40 plus Augen)
 */
JudgedT judgeSmear( const doko::Game &game, int samples, std::uint64_t seed, std::vector<doko::CardValueT> &values )
{
    doko::StrongOptionsT options;
    options.m_exactTricks = SmearExact;
    // The full count with many cards to judge (on lead, or free to discard): fewer deals, at least 180, so that a
    // task stays quick; the comparison is paired (every card in the same deals), so this costs little accuracy.
    const int count = static_cast<int>( distinctLegal( game ).size() );
    if ( count > 5 )
        samples = samples > SmearLook ? std::max( SmearMinFull, samples * 5 / count ) : SmearLook * 3 / 5;
    values = doko::evaluateCards( game, samples, seed, options );
    std::vector<Card>   cards;
    std::vector<double> value;
    for ( const doko::CardValueT &v : values )
    {
        cards.push_back( v.m_card );
        value.push_back( v.m_value );
    }
    return judge( cards, value, SmearEqual );
}

/** @brief The principle behind the best card of S1, as a text key; "why.s1.other" when none of the lesson's
 *         principles explains it (such moments are not asked).
 *  @param[in] game the moment
 *  @param[in] j the judgement of the cards
 *  @return the key of the explanation
 */
std::string smearCase( const doko::Game &game, const JudgedT &j )
{
    const Card best = j.m_cards.front();
    const Card next = j.m_right < static_cast<int>( j.m_cards.size() ) ? j.m_cards[ j.m_right ] : best; // best wrong
    Card       top;
    const int  ahead              = trickLeader( game, top );
    const bool ours               = game.partyOf( ahead ) == game.partyOf( 0 );
    const bool last               = game.current().m_played == doko::PlayerCount - 1;
    const bool takes              = doko::beats( best, top, game.type(), game.rules() );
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

/** A moment found for a card question (S1, S4, S5): the game, the judgement of the cards and the averages. */
struct ChoiceT
{
    std::optional<doko::Game>     m_game;   ///< the game at the moment
    JudgedT                       m_judged; ///< the cards, best first, and the right ones
    std::vector<doko::CardValueT> m_values; ///< the strong bot's averages per card
};

using MomentFnT = std::function<bool( const doko::Game &, doko::Rng &, doko::Game & )>; ///< finds a moment in a game
using CaseFnT   = std::function<std::string( const doko::Game &, const JudgedT & )>;    ///< the principle's text key

/** @brief Looks for a clear moment for a card question: bot games, a moment in each, a quick look with few deals,
 *         then the full count. Only moments whose best card one of the lesson's principles explains are taken.
 *  @param[in] rules the settings
 *  @param[in] need the margin of the best card over the first wrong one (utility)
 *  @param[in] solo the games are solos (else normal games)
 *  @param[in] moment finds the moment in a finished game
 *  @param[in] principle the principle of a judgement; the lesson's "other" key (ending in ".other") rejects it
 *  @param[in] thin a principle taken only every other time (it would be the most frequent), or empty
 *  @param[in,out] rng random numbers
 *  @return the moment found
 */
ChoiceT findChoice( const doko::RulesT &rules, double need, bool solo, const MomentFnT &moment,
                    const CaseFnT &principle, const std::string &thin, doko::Rng &rng )
{
    auto explains = [&]( const std::string &key )
    { return key.size() < 6 || key.substr( key.size() - 6 ) != ".other"; };
    ChoiceT                   best;
    std::optional<doko::Game> fallback; // the clearest after the quick look, if none passes
    double                    fallbackMargin = -1e9;
    std::uint64_t             fallbackSeed   = 0;
    auto                      game           = [&]() { return botGame( rules, rng, !solo, solo ? 1.0 : 0.0 ); };
    for ( int tries = 0;
          tries < SmearGames * 3 / 2 && best.m_judged.m_margin < need && !( tries >= SmearGames && best.m_game );
          ++tries )
    {
        if ( tries >= SmearGames && fallback )
        {
            // Past the usual number of games: the clearest of the quick looks, if the full count still explains it.
            std::vector<doko::CardValueT> values;
            const JudgedT                 j = judgeSmear( *fallback, SmearFull, fallbackSeed, values );
            if ( j.m_right <= 2 && j.m_margin > SmearEqual && explains( principle( *fallback, j ) ) )
            {
                best.m_game   = fallback;
                best.m_judged = j;
                best.m_values = values;
                break;
            }
            fallback.reset();
            fallbackMargin = -1e9;
        }
        const doko::Game full = game();
        doko::Game       at   = full;
        if ( !moment( full, rng, at ) )
            continue;
        const std::uint64_t           look = rng.next();
        const std::uint64_t           seed = rng.next();
        std::vector<doko::CardValueT> values;
        const JudgedT                 quick = judgeSmear( at, SmearLook, look, values );
        const std::string             key   = principle( at, quick );
        const bool explained                = explains( key ) && ( thin.empty() || key != thin || rng.chance( 0.5 ) );
        if ( quick.m_right <= 2 && quick.m_margin > std::max( fallbackMargin, SmearEqual ) && explained )
        {
            fallback       = at;
            fallbackMargin = quick.m_margin;
            fallbackSeed   = seed;
        }
        if ( quick.m_margin < need - SmearLookSlack || quick.m_right > 2 || !explained )
            continue;
        const JudgedT j = judgeSmear( at, SmearFull, seed, values );
        if ( j.m_right <= 2 && j.m_margin > std::max( best.m_judged.m_margin, SmearEqual ) &&
             explains( principle( at, j ) ) )
        {
            best.m_game   = at;
            best.m_judged = j;
            best.m_values = values;
        }
    }
    for ( int tries = 0; tries < SmearGames && !best.m_game && !fallback; ++tries )
    {
        // Nothing clear enough: the first moment whose full count a principle explains, whatever its margin.
        const doko::Game full = game();
        doko::Game       at   = full;
        if ( !moment( full, rng, at ) )
            continue;
        std::vector<doko::CardValueT> values;
        const JudgedT                 j = judgeSmear( at, SmearLook, rng.next(), values );
        if ( j.m_right > 2 || j.m_margin <= SmearEqual || !explains( principle( at, j ) ) )
            continue;
        const JudgedT f = judgeSmear( at, SmearFull, rng.next(), values );
        if ( f.m_right <= 2 && f.m_margin > 0.0 && explains( principle( at, f ) ) )
        {
            best.m_game   = at;
            best.m_judged = f;
            best.m_values = values;
        }
    }
    while ( !best.m_game && !fallback )
    {
        // Nothing usable yet (very unlikely): any moment will do.
        const doko::Game full = game();
        doko::Game       at   = full;
        if ( moment( full, rng, at ) )
            fallback = at;
    }
    if ( !best.m_game )
    {
        best.m_game   = fallback;
        best.m_judged = judgeSmear( *best.m_game, SmearFull, fallbackSeed, best.m_values );
        if ( best.m_judged.m_right == static_cast<int>( best.m_judged.m_cards.size() ) )
            best.m_judged.m_right = 1; // all alike after all (very rare): the best count stands alone
    }
    return best;
}

/** @brief The card question of a found moment, with its explanation: the principle, and the averages of the best
 *         card and of the best wrong one offered ({0} to {5}), then the lesson's own values.
 *  @param[in] choice the moment
 *  @param[in] after the step whose cards are the choices
 *  @param[in] choices the cards offered
 *  @param[in] mask the right ones among them
 *  @param[in] prompt the question's text key
 *  @param[in] explain the principle's text key
 *  @param[in] extra the values from {6} on
 *  @return the question
 */
QuestionT choiceExplained( const ChoiceT &choice, int after, const std::vector<Card> &choices, int mask,
                           const char *prompt, const std::string &explain, const std::vector<std::string> &extra )
{
    const JudgedT &j     = choice.m_judged;
    QuestionT      q     = cardQuestion( after, choices, mask, prompt );
    const Card     right = j.m_cards.front();
    Card           wrong = right;
    for ( const Card &c : j.m_cards )
        if ( std::find( choices.begin(), choices.end(), c ) != choices.end() &&
             std::find( j.m_cards.begin(), j.m_cards.begin() + j.m_right, c ) == j.m_cards.begin() + j.m_right )
        {
            wrong = c;
            break;
        }
    auto valueOf = [&]( Card c )
    {
        for ( const doko::CardValueT &v : choice.m_values )
            if ( v.m_card == c )
                return v;
        return doko::CardValueT{ c };
    };
    const doko::CardValueT r = valueOf( right ), w = valueOf( wrong );
    q.m_explain     = explain;
    q.m_explainArgs = { cardArg( right ), std::to_string( std::lround( r.m_points ) ), signedText( r.m_score ),
                        cardArg( wrong ), std::to_string( std::lround( w.m_points ) ), signedText( w.m_score ) };
    q.m_explainArgs.insert( q.m_explainArgs.end(), extra.begin(), extra.end() );
    return q;
}

/** @brief The own hand before a card question, with the trick's number, the party and the Augen so far.
 *  @param[in] game the moment
 *  @param[in] text the text key
 *  @return the step
 */
StepT handBefore( const doko::Game &game, const std::string &text )
{
    StepT hand  = handStep( game.hand( 0 ) );
    hand.m_text = text;
    hand.m_args = { std::to_string( game.trickIndex() + 1 ),
                    "party." + std::to_string( static_cast<int>( game.partyOf( 0 ) ) ),
                    std::to_string( game.pointsOf( doko::PartyE::RE ) ),
                    std::to_string( game.pointsOf( doko::PartyE::KONTRA ) ),
                    "seat." + std::to_string( std::max( 0, game.declarer() ) ) };
    return hand;
}

/** @brief S1, Schmieren oder sparen: a running trick from a bot game and the question which card seat 0 adds.
 *  @param[in,out] task the task
 *  @param[in] rung m_length where seat 0 sits (0 last, 1 not last, 2 either), m_tolerance the margin (utility),
 *             m_aids the partner named in the situation
 *  @param[in,out] rng random numbers
 */
void makeSmearTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    // Half the tasks with the partner ahead (schmieren, sparen), half with an opponent ahead (Lusche, übernehmen):
    // left alone, „knapp übernehmen“ would be the clearest and so the most frequent answer.
    const bool    partnerAhead = rng.chance( 0.5 );
    const ChoiceT choice       = findChoice(
        task.m_rules, rung.m_tolerance, false,
        [&]( const doko::Game &full, doko::Rng &r, doko::Game &at )
        {
            if ( !smearMoment( full, rung.m_length, r, at ) )
                return false;
            Card top;
            return ( at.partyOf( trickLeader( at, top ) ) == at.partyOf( 0 ) ) == partnerAhead;
        },
        smearCase, "why.s1.just", rng );
    const doko::Game &game = *choice.m_game;
    setParties( task, game );
    task.m_partiesShown = true;
    task.m_hand         = game.hand( 0 );
    task.m_steps.push_back( handBefore( game, "s1.hand" ) );

    std::vector<Card> choices;
    const int         mask = offer( choice.m_judged, game, SmearChoices, rng, choices );
    Card              top;
    const int         ahead = trickLeader( game, top );
    const bool        ours  = game.partyOf( ahead ) == game.partyOf( 0 );
    const bool        last  = game.current().m_played == doko::PlayerCount - 1;
    std::string       text  = std::string( "s1.sit." ) + ( ours ? "ours" : "theirs" ) + ( last ? ".last" : ".more" );
    if ( rung.m_aids > 0 )
        text += ".hint";
    const int after = doko::PlayerCount - 1 - game.current().m_played; // players after seat 0
    StepT     sit =
        situationStep( text, { "seat." + std::to_string( ahead ), cardArg( top ), std::to_string( after ) }, choices );
    sit.m_view = tableView( game );
    task.m_steps.push_back( sit );
    task.m_questions.push_back( choiceExplained( choice, 1, choices, mask, "q.s1", smearCase( game, choice.m_judged ),
                                                 { "seat." + std::to_string( ahead ) } ) );
}

// --- S4: Was spiele ich aus? ---------------------------------------------------------------------------------------

/** @brief How often a group was led in the finished tricks.
 *  @param[in] game the game
 *  @param[in] group a suit 0 to 3 or TrumpGroup
 *  @return the number of tricks led with it
 */
int timesLed( const doko::Game &game, int group )
{
    int n = 0;
    for ( const doko::TrickT &t : game.tricks() )
        n += doko::followGroup( t.m_cards[ 0 ], game.type() ) == group ? 1 : 0;
    return n;
}

/** @brief The seat 0 plays with in a normal game (from the true parties; the lesson asks only when they are known).
 *  @param[in] game the game
 *  @return the partner's seat
 */
int partnerOf( const doko::Game &game )
{
    for ( int p = 1; p < doko::PlayerCount; ++p )
        if ( game.partyOf( p ) == game.partyOf( 0 ) )
            return p;
    return 0;
}

/** @brief A moment of a normal bot game in which seat 0 leads (S4).
 *  @param[in] game the finished bot game
 *  @param[in] when 0: early (tricks 2 to 4), 1: later (from trick 4), 2: either
 *  @param[in,out] rng random numbers
 *  @param[out] moment the game at that moment
 *  @return false when the game has none (no Schweine, all parties known to seat 0, three cards or more)
 */
bool leadMoment( const doko::Game &game, int when, doko::Rng &rng, doko::Game &moment )
{
    if ( game.swinesSeat() >= 0 )
        return false;
    const int        n    = static_cast<int>( game.tricks().size() );
    const int        from = when == 1 ? 3 : 1;
    const int        to   = when == 0 ? 3 : n - 4;
    std::vector<int> tricks;
    for ( int k = from; k <= to; ++k )
        tricks.push_back( k );
    rng.shuffle( tricks );
    for ( const int k : tricks )
    {
        if ( game.tricks()[ k ].m_leader != 0 )
            continue;
        doko::Game g = replayTo( game, k, 0 );
        if ( distinctLegal( g ).size() < 3 || !partiesKnown( g ) )
            continue;
        moment = g;
        return true;
    }
    return false;
}

/** @brief The principle behind the best lead of S4, as a text key; "why.s4.other" when none explains it.
 *  @param[in] game the moment, seat 0 to lead
 *  @param[in] j the judgement of the cards
 *  @return the key of the explanation
 */
std::string leadCase( const doko::Game &game, const JudgedT &j )
{
    const Card               best  = j.m_cards.front();
    const Card               next  = j.m_right < static_cast<int>( j.m_cards.size() ) ? j.m_cards[ j.m_right ] : best;
    const int                group = doko::followGroup( best, game.type() );
    const std::array<int, 4> voids = shownVoids( game );
    const int                mate  = partnerOf( game );
    auto                     opponentOut = [&]( int g )
    {
        for ( int p = 1; p < doko::PlayerCount; ++p )
            if ( p != mate && ( ( voids[ p ] >> g ) & 1 ) )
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
    if ( best.m_rank == doko::RankE::ACE && !opponentOut( group ) && doko::runChance( game, 0, best.m_suit ) >= 0.5 )
        return timesLed( game, group ) == 0 ? "why.s4.ace" : "why.s4.ace_again";
    if ( ( ( voids[ mate ] >> group ) & 1 ) && doko::points( best ) < 10 )
        return "why.s4.partner_void";
    return "why.s4.other";
}

/** @brief S4, Was spiele ich aus?: seat 0 leads in a normal bot game; which card.
 *  @param[in,out] task the task
 *  @param[in] rung m_length when (0 early, 1 later, 2 either), m_tolerance the margin (utility)
 *  @param[in,out] rng random numbers
 */
void makeLeadTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const ChoiceT choice = findChoice(
        task.m_rules, rung.m_tolerance, false, [&]( const doko::Game &full, doko::Rng &r, doko::Game &at )
        { return leadMoment( full, rung.m_length, r, at ); }, leadCase, "why.s4.trump", rng );
    const doko::Game &game = *choice.m_game;
    setParties( task, game );
    task.m_partiesShown = true;
    task.m_hand         = game.hand( 0 );
    task.m_steps.push_back( handBefore( game, "s1.hand" ) );

    std::vector<Card> choices;
    const int         mask = offer( choice.m_judged, game, SmearChoices, rng, choices );
    const int         mate = partnerOf( game );
    StepT             sit  = situationStep( "s4.sit", { "seat." + std::to_string( mate ) }, choices );
    sit.m_view             = tableView( game );
    task.m_steps.push_back( sit );
    const Card best = choice.m_judged.m_cards.front();
    const int  pct  = doko::isTrump( best, game.type() )
                          ? 0
                          : static_cast<int>( std::lround( 100.0 * doko::runChance( game, 0, best.m_suit ) ) );
    task.m_questions.push_back( choiceExplained( choice, 1, choices, mask, "q.s4", leadCase( game, choice.m_judged ),
                                                 { "seat." + std::to_string( mate ), std::to_string( pct ) } ) );
}

// --- S6: Abwerfen --------------------------------------------------------------------------------------------------

/** @brief A moment of a normal bot game in which seat 0 cannot follow the group led (TSR 5.2.3: any card may go).
 *  @param[in] game the finished bot game
 *  @param[in] where 0: seat 0 plays last; 1: someone plays after him; 2: either
 *  @param[in,out] rng random numbers
 *  @param[out] moment the game at that moment
 *  @return false when the game has none (no Schweine, all parties known to seat 0, three to six different cards, two
 *          of them plain)
 */
bool discardMoment( const doko::Game &game, int where, doko::Rng &rng, doko::Game &moment )
{
    if ( game.swinesSeat() >= 0 )
        return false;
    std::vector<int> tricks;
    for ( int k = 1; k + 2 < static_cast<int>( game.tricks().size() ); ++k )
        tricks.push_back( k );
    rng.shuffle( tricks );
    for ( const int k : tricks )
    {
        const doko::TrickT &t   = game.tricks()[ k ];
        const int           pos = ( doko::PlayerCount - t.m_leader ) % doko::PlayerCount;
        if ( pos == 0 || ( where == 0 && pos != 3 ) || ( where == 1 && pos == 3 ) )
            continue;
        doko::Game g   = replayTo( game, k, pos );
        const int  led = doko::followGroup( g.current().m_cards[ 0 ], g.type() );
        bool       has = false;
        for ( const Card &c : g.hand( 0 ) )
            has = has || doko::followGroup( c, g.type() ) == led;
        // Three to six different cards: a real choice, and a count quick enough for a phone.
        const size_t kinds = distinctLegal( g ).size();
        // Two different plain cards at least: something to throw off, not only trumps to play.
        int plain = 0;
        for ( const Card &c : distinctLegal( g ) )
            plain += doko::isTrump( c, g.type() ) ? 0 : 1;
        if ( has || kinds < 3 || kinds > 6 || plain < 2 || !partiesKnown( g ) )
            continue;
        moment = g;
        return true;
    }
    return false;
}

/** @brief The principle behind the best discard of S6, as a text key; "why.s6.other" when none explains it (the
 *         best card a trump: that is S1's stechen, not this lesson).
 *  @param[in] game the moment
 *  @param[in] j the judgement of the cards
 *  @return the key of the explanation
 */
std::string discardCase( const doko::Game &game, const JudgedT &j )
{
    const Card best = j.m_cards.front();
    const Card next = j.m_right < static_cast<int>( j.m_cards.size() ) ? j.m_cards[ j.m_right ] : best;
    if ( doko::isTrump( best, game.type() ) )
        return "why.s6.other";
    Card       top;
    const int  ahead = trickLeader( game, top );
    const bool ours  = game.partyOf( ahead ) == game.partyOf( 0 );
    const bool last  = game.current().m_played == doko::PlayerCount - 1;
    if ( ours && doko::points( best ) >= 10 && doko::points( next ) < 10 )
        return last ? "why.s6.smear" : "why.s6.smear_early";
    if ( doko::isTrump( next, game.type() ) && ours )
        return "why.s6.no_trump"; // the trick is the partner's already: no need to trump it
    if ( doko::points( best ) >= 10 )
        return "why.s6.other";
    // The last card of its suit in the hand: the player becomes free in it and may trump it later.
    int left = 0;
    for ( const Card &c : game.hand( 0 ) )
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

/** @brief S6, Abwerfen: seat 0 cannot follow; which card to throw (or trump, where that is clearly wrong).
 *  @param[in,out] task the task
 *  @param[in] rung m_length where seat 0 sits (0 last, 1 not last, 2 either), m_tolerance the margin (utility)
 *  @param[in,out] rng random numbers
 */
void makeDiscardTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const ChoiceT choice = findChoice(
        task.m_rules, rung.m_tolerance, false, [&]( const doko::Game &full, doko::Rng &r, doko::Game &at )
        { return discardMoment( full, rung.m_length, r, at ); }, discardCase, "why.s6.no_trump", rng );
    const doko::Game &game = *choice.m_game;
    setParties( task, game );
    task.m_partiesShown = true;
    task.m_hand         = game.hand( 0 );
    task.m_steps.push_back( handBefore( game, "s1.hand" ) );

    std::vector<Card> choices;
    const int         mask = offer( choice.m_judged, game, SmearChoices, rng, choices );
    Card              top;
    const int         ahead = trickLeader( game, top );
    const bool        last  = game.current().m_played == doko::PlayerCount - 1;
    const int         led   = doko::followGroup( game.current().m_cards[ 0 ], game.type() );
    StepT sit  = situationStep( last ? "s6.sit.last" : "s6.sit.more",
                                { "seat." + std::to_string( ahead ), cardArg( top ), "suit." + std::to_string( led ) },
                                choices );
    sit.m_view = tableView( game );
    task.m_steps.push_back( sit );
    const Card best = choice.m_judged.m_cards.front();
    task.m_questions.push_back( choiceExplained(
        choice, 1, choices, mask, "q.s6", discardCase( game, choice.m_judged ),
        { "seat." + std::to_string( ahead ), "suit." + std::to_string( static_cast<int>( best.m_suit ) ) } ) );
}

// --- S5: Gegen das Solo --------------------------------------------------------------------------------------------

/** @brief A moment of a bot solo in which seat 0 plays against the soloist (S5).
 *  @param[in] game the finished bot game (a solo)
 *  @param[in] where 0: seat 0 adds a card to a trick, 1: seat 0 leads, 2: either
 *  @param[in,out] rng random numbers
 *  @param[out] moment the game at that moment
 *  @return false when the game has none (seat 0 the soloist, fewer than three cards, one card to choose from)
 */
bool soloMoment( const doko::Game &game, int where, doko::Rng &rng, doko::Game &moment )
{
    if ( game.contract() != doko::ContractE::SOLO || game.declarer() <= 0 )
        return false;
    std::vector<int> tricks;
    for ( int k = 0; k + 2 < static_cast<int>( game.tricks().size() ); ++k ) // three cards or more in the hand
        tricks.push_back( k );
    rng.shuffle( tricks );
    for ( const int k : tricks )
    {
        const int pos = ( doko::PlayerCount - game.tricks()[ k ].m_leader ) % doko::PlayerCount; // seat 0's place
        if ( ( where == 0 && pos == 0 ) || ( where == 1 && pos != 0 ) )
            continue;
        doko::Game g = replayTo( game, k, pos );
        // A soloist with both Kreuz-Damen replays as a wedding (replayPrefix): such games are left out.
        if ( distinctLegal( g ).size() < 2 || g.contract() != doko::ContractE::SOLO || g.declarer() != game.declarer() )
            continue;
        moment = g;
        return true;
    }
    return false;
}

/** @brief The principle behind the best card against a solo, as a text key; "why.s5.other" when none explains it.
 *  @param[in] game the moment
 *  @param[in] j the judgement of the cards
 *  @return the key of the explanation
 */
std::string soloCase( const doko::Game &game, const JudgedT &j )
{
    const Card              best    = j.m_cards.front();
    const Card              next    = j.m_right < static_cast<int>( j.m_cards.size() ) ? j.m_cards[ j.m_right ] : best;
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

/** @brief The text key of a solo kind for the hand step of S5.
 *  @param[in] type the kind of solo
 *  @return "s5.hand." and the kind
 */
std::string soloHandText( doko::GameTypeE type )
{
    switch ( type )
    {
    case doko::GameTypeE::SOLO_QUEENS: return "s5.hand.queens";
    case doko::GameTypeE::SOLO_JACKS: return "s5.hand.jacks";
    case doko::GameTypeE::SOLO_CLUBS: return "s5.hand.clubs";
    case doko::GameTypeE::SOLO_SPADES: return "s5.hand.spades";
    case doko::GameTypeE::SOLO_HEARTS: return "s5.hand.hearts";
    default: return "s5.hand.diamonds";
    }
}

/** @brief S5, Gegen das Solo: seat 0 plays against a bot's solo; which card to lead or add.
 *  @param[in,out] task the task
 *  @param[in] rung m_length where (0 adding to a trick, 1 leading, 2 either), m_tolerance the margin (utility)
 *  @param[in,out] rng random numbers
 */
void makeSoloDefenceTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const ChoiceT choice = findChoice(
        task.m_rules, rung.m_tolerance, true, [&]( const doko::Game &full, doko::Rng &r, doko::Game &at )
        { return soloMoment( full, rung.m_length, r, at ); }, soloCase, "why.s5.ace", rng );
    const doko::Game &game = *choice.m_game;
    setParties( task, game );
    task.m_partiesShown = true;
    task.m_hand         = game.hand( 0 );
    task.m_steps.push_back( handBefore( game, soloHandText( game.type() ) ) );

    std::vector<Card> choices;
    const int         mask = offer( choice.m_judged, game, SmearChoices, rng, choices );
    const std::string solo = "seat." + std::to_string( game.declarer() );
    StepT             sit;
    if ( game.current().m_played == 0 )
        sit = situationStep( "s5.sit.lead", { solo }, choices );
    else
    {
        Card      top;
        const int ahead = trickLeader( game, top );
        sit             = situationStep( ahead == game.declarer() ? "s5.sit.soloist" : "s5.sit.ours",
                                         { "seat." + std::to_string( ahead ), cardArg( top ), solo }, choices );
    }
    sit.m_view = tableView( game );
    task.m_steps.push_back( sit );
    task.m_questions.push_back(
        choiceExplained( choice, 1, choices, mask, "q.s5", soloCase( game, choice.m_judged ), { solo } ) );
}

// --- S2: Endspiel --------------------------------------------------------------------------------------------------

/** @brief Splits a value of doko::solveEndgameScore into game points and Augen.
 *  @param[in] value the value
 *  @param[out] augen the Augen
 *  @return the game points
 */
int splitValue( int value, int &augen )
{
    int points = value / doko::EndgameScoreUnit;
    if ( value - points * doko::EndgameScoreUnit < 0 )
        --points; // rounded towards minus infinity
    augen = value - points * doko::EndgameScoreUnit;
    return points;
}

/** @brief Plays the rest of a game as the exact solver would: each side the card best for it.
 *  @param[in] game the position
 *  @return the finished game
 */
doko::Game bestLine( doko::Game game )
{
    while ( !game.isOver() )
    {
        const doko::PartyE mover = game.partyOf( game.toPlay() );
        Card               pick  = game.legal().front();
        int                most  = std::numeric_limits<int>::min();
        for ( const Card &c : distinctLegal( game ) )
        {
            doko::Game next = game;
            next.play( c );
            const int v = doko::solveEndgameScore( next, mover );
            if ( v > most )
            {
                most = v;
                pick = c;
            }
        }
        game.play( pick );
    }
    return game;
}

/** @brief The special points a party gets at the end of a game, per kind.
 *  @param[in] game the finished game
 *  @param[in] party the party
 *  @param[in] what the key of the score line ("karlchen", "doppelkopf", "fox")
 *  @return the party's lines of that kind minus the other party's
 */
int specialFor( const doko::Game &game, doko::PartyE party, const char *what )
{
    int n = 0;
    for ( const doko::ScoreLineT &line : game.score().m_lines )
        if ( line.m_what == what )
            n += line.m_party == party ? line.m_points : -line.m_points;
    return n;
}

/** @brief The text key that says what the endgame turns on: a special point, or a line of Augen.
 *  @param[in] right the game played out after the right card
 *  @param[in] wrong the game played out after the best wrong card
 *  @param[in] party the player's party
 *  @return the key
 */
std::string endgameCase( const doko::Game &right, const doko::Game &wrong, doko::PartyE party )
{
    if ( specialFor( right, party, "karlchen" ) != specialFor( wrong, party, "karlchen" ) )
        return "why.s2.karlchen";
    if ( specialFor( right, party, "doppelkopf" ) != specialFor( wrong, party, "doppelkopf" ) )
        return "why.s2.doppelkopf";
    if ( specialFor( right, party, "fox" ) != specialFor( wrong, party, "fox" ) )
        return "why.s2.fox";
    return "why.s2.line";
}

/** @brief S2 with open hands: a position of the last tricks of a bot game, solved exactly.
 *  @param[in,out] task the task
 *  @param[in] rung m_length the tricks left (2 or 3)
 *  @param[in,out] rng random numbers
 */
void makeOpenEndgame( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const int                 left = std::max( 2, rung.m_length );
    std::optional<doko::Game> found;
    JudgedT                   j;
    for ( int tries = 0; ( tries < EndGames && j.m_margin <= 0.0 ) || !found; ++tries )
    {
        const doko::Game game = botGame( task.m_rules, rng );
        if ( game.swinesSeat() >= 0 )
            continue; // Schweine: not in this lesson
        const int               k     = game.rules().trickCount() - left;
        const doko::TrickT     &t     = game.tricks()[ k ];
        const doko::Game        at    = replayTo( game, k, ( doko::PlayerCount - t.m_leader ) % doko::PlayerCount );
        const std::vector<Card> cards = distinctLegal( at );
        if ( cards.size() < 2 )
            continue;
        std::vector<double> value;
        for ( const Card &c : cards )
        {
            doko::Game next = at;
            next.play( c );
            int augen = 0;
            value.push_back( splitValue( doko::solveEndgameScore( next, at.partyOf( 0 ) ), augen ) );
        }
        const JudgedT judged = judge( cards, value, 0.0 );
        if ( !found || judged.m_margin > j.m_margin )
        {
            found = at;
            j     = judged;
        }
    }
    if ( j.m_right == static_cast<int>( j.m_cards.size() ) )
        j.m_right = 1; // no position with a wrong card found (very rare): the first card stands alone
    const doko::Game &moment = *found;
    setParties( task, moment );
    task.m_partiesShown = true;
    task.m_hand         = moment.hand( 0 );

    std::vector<Card> choices;
    const int         mask = offer( j, moment, 4, rng, choices );
    TableViewT        view = tableView( moment );
    for ( int p = 1; p < doko::PlayerCount; ++p )
    {
        view.m_hands[ p ] = moment.hand( p );
        sortForShow( view.m_hands[ p ], moment );
    }
    std::vector<Card> other = moment.hand( 0 ); // the own cards not allowed now
    for ( const Card &c : choices )
        other.erase( std::find( other.begin(), other.end(), c ) );
    for ( const Card &c : distinctLegal( moment ) )
        other.erase( std::remove( other.begin(), other.end(), c ), other.end() );
    const std::string party = "party." + std::to_string( task.m_parties[ 0 ] );
    StepT             sit   = situationStep( other.empty() ? "s2.sit" : "s2.sit_more",
                                             { party, other.empty() ? "" : cardArg( other.front() ),
                                               std::to_string( moment.pointsOf( doko::PartyE::RE ) ),
                                               std::to_string( moment.pointsOf( doko::PartyE::KONTRA ) ) },
                                             choices );
    sit.m_view              = view;
    task.m_steps.push_back( sit );

    QuestionT  q  = cardQuestion( 0, choices, mask, "q.s2" );
    const Card r  = j.m_cards.front();
    const Card w  = j.m_cards[ std::min( j.m_right, static_cast<int>( j.m_cards.size() ) - 1 ) ];
    doko::Game gr = moment, gw = moment;
    gr.play( r );
    gw.play( w );
    gr                       = bestLine( gr );
    gw                       = bestLine( gw );
    const doko::PartyE own   = moment.partyOf( 0 );
    auto               score = [&]( const doko::Game &g )
    {
        const int value = g.score().m_value * ( own == doko::PartyE::RE ? 1 : -1 );
        return ( value > 0 ? "+" : "" ) + std::to_string( value );
    };
    q.m_explain     = endgameCase( gr, gw, own );
    q.m_explainArgs = { cardArg( r ), party,        std::to_string( gr.pointsOf( own ) ),
                        score( gr ),  cardArg( w ), std::to_string( gw.pointsOf( own ) ),
                        score( gw ) };
    task.m_questions.push_back( q );
}

/** @brief Judges seat 0's cards over the deals of the unseen cards that fit (the parties as they are), each solved
 *         exactly.
 *  @param[in] game the position
 *  @param[in] deals the deals
 *  @param[in] seed the random numbers
 *  @param[out] augen per card of the result the average Augen of seat 0's party
 *  @return the judgement on the average game points
 */
JudgedT judgeHidden( const doko::Game &game, int deals, std::uint64_t seed, std::vector<double> &augen )
{
    const std::vector<Card> cards = distinctLegal( game );
    std::vector<double>     sum( cards.size(), 0.0 );
    augen.assign( cards.size(), 0.0 );
    // The deals first, one after the other (the same seed, the same deals) ...
    doko::Rng               rng( seed );
    std::vector<doko::Game> worlds;
    for ( int tries = 0; static_cast<int>( worlds.size() ) < deals && tries < deals * 4; ++tries )
    {
        double                          weight = 1.0;
        const std::optional<doko::Game> world  = doko::sampleWorld( game, 0, rng, weight, 1.0, false );
        if ( !world )
            continue;
        bool same = true;
        for ( int p = 0; p < doko::PlayerCount; ++p )
            same = same && world->partyOf( p ) == game.partyOf( p );
        if ( same )
            worlds.push_back( *world );
    }
    // ... then solved on all cores: each card in each deal.
    const int        jobs = static_cast<int>( worlds.size() * cards.size() );
    std::vector<int> value( jobs, 0 );
    std::atomic<int> next{ 0 };
    auto             work = [&]()
    {
        for ( int at = next++; at < jobs; at = next++ )
        {
            doko::Game g = worlds[ at / cards.size() ];
            g.play( cards[ at % cards.size() ] );
            value[ at ] = doko::solveEndgameScore( g, game.partyOf( 0 ) );
        }
    };
    const int threads = static_cast<int>( std::min( 8u, std::max( 1u, std::thread::hardware_concurrency() ) ) );
    std::vector<std::thread> pool;
    for ( int t = 1; t < threads; ++t )
        pool.emplace_back( work );
    work();
    for ( std::thread &t : pool )
        t.join();
    for ( int at = 0; at < jobs; ++at )
    {
        int a = 0;
        sum[ at % cards.size() ] += splitValue( value[ at ], a );
        augen[ at % cards.size() ] += a;
    }
    const int found = std::max<int>( 1, static_cast<int>( worlds.size() ) );
    for ( size_t i = 0; i < cards.size(); ++i )
    {
        sum[ i ] /= found;
        augen[ i ] /= found;
    }
    JudgedT             j = judge( cards, sum, EndEqual );
    std::vector<double> sorted;
    for ( const Card &c : j.m_cards )
        sorted.push_back( augen[ std::find( cards.begin(), cards.end(), c ) - cards.begin() ] );
    augen = sorted;
    return j;
}

/** @brief S2 with hidden hands: seat 0 leads to the third trick from the end; he sees the cards still out, not who
 *         holds them, and the voids shown. The truth is the average over the deals that fit.
 *  @param[in,out] task the task
 *  @param[in] rung m_length the tricks left, m_tolerance the margin in tenths of a game point
 *  @param[in,out] rng random numbers
 */
void makeHiddenEndgame( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const int                 left = std::max( 2, rung.m_length );
    const double              need = rung.m_tolerance / 10.0;
    std::optional<doko::Game> best;
    JudgedT                   bestJudged;
    std::vector<double>       bestAugen;
    int                       full = 0;
    for ( int tries = 0; ( tries < EndGames && full < EndHiddenTries && bestJudged.m_margin < need ) || !best; ++tries )
    {
        const doko::Game game = botGame( task.m_rules, rng );
        const int        k    = game.rules().trickCount() - left;
        if ( game.swinesSeat() >= 0 || game.tricks()[ k ].m_leader != 0 )
            continue;
        const doko::Game moment = replayTo( game, k, 0 );
        if ( distinctLegal( moment ).size() < 3 )
            continue; // three different cards: a real choice (and the layout of the table wants three)
        std::vector<double> augen;
        const JudgedT       quick = judgeHidden( moment, EndLook, rng.next(), augen );
        const std::uint64_t seed  = rng.next();
        if ( best && ( quick.m_margin < need - EndLookSlack || quick.m_right > 2 ) )
            continue;
        ++full;
        const JudgedT j = judgeHidden( moment, EndFull, seed, augen );
        if ( !best || ( j.m_right <= 2 && j.m_margin > bestJudged.m_margin ) )
        {
            best       = moment;
            bestJudged = j;
            bestAugen  = augen;
        }
    }
    if ( bestJudged.m_right == static_cast<int>( bestJudged.m_cards.size() ) )
        bestJudged.m_right = 1; // all alike after all (very rare): the best count stands alone
    const doko::Game &game = *best;
    setParties( task, game );
    task.m_partiesShown = true;
    task.m_hand         = game.hand( 0 );

    std::vector<Card> choices;
    const int         mask = offer( bestJudged, game, 3, rng, choices );
    TableViewT        view = tableView( game );
    for ( int p = 1; p < doko::PlayerCount; ++p )
        view.m_pool.insert( view.m_pool.end(), game.hand( p ).begin(), game.hand( p ).end() );
    sortForShow( view.m_pool, game );
    const std::string party = "party." + std::to_string( task.m_parties[ 0 ] );
    StepT             sit   = situationStep( "s2.sit_hidden",
                                             { party, "", std::to_string( game.pointsOf( doko::PartyE::RE ) ),
                                               std::to_string( game.pointsOf( doko::PartyE::KONTRA ) ) },
                                             choices );
    sit.m_view              = view;
    task.m_steps.push_back( sit );

    QuestionT q     = cardQuestion( 0, choices, mask, "q.s2" );
    const int w     = std::min( bestJudged.m_right, static_cast<int>( bestJudged.m_cards.size() ) - 1 );
    q.m_explain     = "why.s2.hidden";
    q.m_explainArgs = { cardArg( bestJudged.m_cards[ 0 ] ),
                        std::to_string( std::lround( bestAugen[ 0 ] ) ),
                        signedText( bestJudged.m_value[ 0 ] ),
                        cardArg( bestJudged.m_cards[ w ] ),
                        std::to_string( std::lround( bestAugen[ w ] ) ),
                        signedText( bestJudged.m_value[ w ] ),
                        party };
    task.m_questions.push_back( q );
}

// --- S3: Solo oder nicht? ------------------------------------------------------------------------------------------

/** The answers of S3: no solo, or a kind of solo (the four Farbsoli are one answer). */
enum class SoloAnswerE : std::uint8_t
{
    NONE,   ///< kein Solo: the normal game
    QUEENS, ///< Damensolo
    JACKS,  ///< Bubensolo
    SUIT,   ///< a Farbsolo (the best of the four)
    ACES    ///< Fleischloser
};

constexpr int SoloAnswers = 5; ///< the number of SoloAnswerE

/** What the rollouts gave for a hand. */
struct SoloJudgedT
{
    std::array<double, SoloAnswers> m_ev     = {}; ///< the average score per answer; lowest() when not tried
    std::array<bool, SoloAnswers>   m_tried  = {}; ///< the answer was played out (a solo needs enough trumps)
    doko::GameTypeE                 m_suit   = doko::GameTypeE::SOLO_CLUBS; ///< the best Farbsolo
    int                             m_best   = 0;                           ///< the best answer
    double                          m_margin = 0.0;                         ///< its lead over the second
};

/** @brief Whether a solo is worth playing out for a hand, as doko::bestSolo asks: at least half the hand trumps
 *         (aces and tens for the Fleischloser).
 *  @param[in] hand the hand
 *  @param[in] kind the solo
 *  @return true when it has a chance
 */
bool soloChance( const std::vector<Card> &hand, doko::GameTypeE kind )
{
    int strong = 0;
    for ( const Card &c : hand )
        strong += kind == doko::GameTypeE::SOLO_ACES
                      ? ( c.m_rank == doko::RankE::ACE || c.m_rank == doko::RankE::TEN ? 1 : 0 )
                      : ( doko::isTrump( c, kind ) ? 1 : 0 );
    return strong * 2 >= static_cast<int>( hand.size() );
}

/** @brief Plays a hand out as the normal game and as each solo it has a chance in.
 *  @param[in] game the normal game, seat 0 to lead
 *  @param[in] deals the deals per kind
 *  @param[in] seed the random numbers (the same deals for every solo)
 *  @return the judgement
 */
SoloJudgedT judgeSolo( const doko::Game &game, int deals, std::uint64_t seed )
{
    SoloJudgedT              j;
    const std::vector<Card> &hand = game.hand( 0 );
    j.m_ev.fill( std::numeric_limits<double>::lowest() );
    const std::pair<SoloAnswerE, doko::GameTypeE> kinds[] = {
        { SoloAnswerE::NONE, doko::GameTypeE::NORMAL },        { SoloAnswerE::QUEENS, doko::GameTypeE::SOLO_QUEENS },
        { SoloAnswerE::JACKS, doko::GameTypeE::SOLO_JACKS },   { SoloAnswerE::SUIT, doko::GameTypeE::SOLO_CLUBS },
        { SoloAnswerE::SUIT, doko::GameTypeE::SOLO_SPADES },   { SoloAnswerE::SUIT, doko::GameTypeE::SOLO_HEARTS },
        { SoloAnswerE::SUIT, doko::GameTypeE::SOLO_DIAMONDS }, { SoloAnswerE::ACES, doko::GameTypeE::SOLO_ACES }
    };
    // Each kind on its own thread (the rollouts are independent and each has its seed): eight at most.
    std::array<double, 8>    ev = {};
    std::vector<std::thread> pool;
    for ( int k = 0; k < 8; ++k )
        if ( k == 0 || soloChance( hand, kinds[ k ].second ) )
            pool.emplace_back(
                [&, k]()
                {
                    ev[ k ] =
                        k == 0 ? doko::rollout( game, 0, deals, seed ).m_evPass
                               : doko::rolloutSolo( game.rules(), hand, 0, 0, kinds[ k ].second, deals, seed ).m_evPass;
                } );
    for ( std::thread &t : pool )
        t.join();
    for ( int k = 0; k < 8; ++k )
    {
        if ( k > 0 && !soloChance( hand, kinds[ k ].second ) )
            continue;
        const int a    = static_cast<int>( kinds[ k ].first );
        j.m_tried[ a ] = true;
        if ( ev[ k ] > j.m_ev[ a ] )
        {
            j.m_ev[ a ] = ev[ k ];
            if ( kinds[ k ].first == SoloAnswerE::SUIT )
                j.m_suit = kinds[ k ].second;
        }
    }
    std::array<double, SoloAnswers> sorted = j.m_ev;
    std::sort( sorted.begin(), sorted.end() );
    j.m_best   = static_cast<int>( std::max_element( j.m_ev.begin(), j.m_ev.end() ) - j.m_ev.begin() );
    j.m_margin = sorted[ SoloAnswers - 1 ] - sorted[ SoloAnswers - 2 ];
    return j;
}

using HandsT = std::array<std::vector<Card>, doko::PlayerCount>; ///< the four hands of a deal

/** @brief A deal for S3. Plain: at random, but with at least one solo worth playing out (doko::bestSolo's test).
 *         Else a hand built for a solo: many trumps of one kind (aces for the Fleischloser), the rest at random;
 *         random deals hardly ever give one, and „kein Solo“ would nearly always be right.
 *  @param[in] rules the settings
 *  @param[in] plain draw at random
 *  @param[in,out] rng random numbers
 *  @return the hands; no hand holds both Kreuz-Damen, so the other game is a normal one
 */
HandsT soloHands( const doko::RulesT &rules, bool plain, doko::Rng &rng )
{
    static const doko::GameTypeE kinds[] = { doko::GameTypeE::SOLO_QUEENS, doko::GameTypeE::SOLO_JACKS,
                                             doko::GameTypeE::SOLO_CLUBS,  doko::GameTypeE::SOLO_SPADES,
                                             doko::GameTypeE::SOLO_HEARTS, doko::GameTypeE::SOLO_DIAMONDS,
                                             doko::GameTypeE::SOLO_ACES };
    const Card                   queen   = { doko::SuitE::CLUBS, doko::RankE::QUEEN };
    for ( ;; )
    {
        HandsT hands;
        if ( plain )
        {
            doko::Rng deal( normalDeal( rules, rng ) );
            hands    = doko::dealHands( rules, deal );
            bool any = false;
            for ( const doko::GameTypeE kind : kinds )
                any = any || soloChance( hands[ 0 ], kind );
            if ( !any )
                continue;
            return hands;
        }
        // Built: the kind, how many of its strong cards, then the rest of the deck at random.
        const doko::GameTypeE kind   = kinds[ rng.below( 7 ) ];
        const bool            colour = kind != doko::GameTypeE::SOLO_QUEENS && kind != doko::GameTypeE::SOLO_JACKS &&
                                       kind != doko::GameTypeE::SOLO_ACES;
        const int             want   = ( colour ? 7 : 4 ) + rng.below( 3 ) + ( rules.m_nines ? 1 : 0 );
        std::vector<Card>     deck   = doko::makeDeck( rules.m_nines );
        rng.shuffle( deck );
        auto strong = [&]( Card c )
        { return kind == doko::GameTypeE::SOLO_ACES ? c.m_rank == doko::RankE::ACE : doko::isTrump( c, kind ); };
        std::vector<Card> mine, rest;
        for ( const Card &c : deck )
            ( strong( c ) && static_cast<int>( mine.size() ) < want ? mine : rest ).push_back( c );
        while ( static_cast<int>( mine.size() ) < rules.handSize() )
        {
            mine.push_back( rest.back() );
            rest.pop_back();
        }
        rng.shuffle( rest );
        hands[ 0 ] = mine;
        for ( int p = 1; p < doko::PlayerCount; ++p )
            hands[ p ].assign( rest.begin() + ( p - 1 ) * rules.handSize(), rest.begin() + p * rules.handSize() );
        bool ok = true;
        for ( const auto &h : hands )
            ok = ok && std::count( h.begin(), h.end(), queen ) < 2;
        if ( ok )
            return hands;
    }
}

/** @brief S3, Solo oder nicht: a hand before the game and the question which game brings the most.
 *  @param[in,out] task the task
 *  @param[in] rung m_tolerance the margin in tenths of a game point, m_aids the counts of trumps shown
 *  @param[in,out] rng random numbers
 */
void makeSoloTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const double need = rung.m_tolerance / 10.0;
    // Kein Solo or a solo: which is to be right is drawn first, so that both come often.
    const bool  plain = rng.chance( SoloPlainShare );
    HandsT      bestHands;
    SoloJudgedT best;
    best.m_margin = -1.0;
    bool match    = false; // the best so far is of the kind drawn
    for ( int tries = 0; tries < SoloTries && !( match && best.m_margin >= need ); ++tries )
    {
        const HandsT        hands = soloHands( task.m_rules, plain, rng );
        const doko::Game    game( task.m_rules, hands, 0 );
        const std::uint64_t look  = rng.next();
        const std::uint64_t full  = rng.next();
        const SoloJudgedT   quick = judgeSolo( game, SoloLook, look );
        const bool          fits  = ( quick.m_best == 0 ) == plain;
        if ( ( !fits && match ) || ( quick.m_margin < need - SoloLookSlack && tries > 0 ) )
            continue;
        const SoloJudgedT j    = judgeSolo( game, SoloFull, full );
        const bool        same = ( j.m_best == 0 ) == plain;
        if ( ( same && !match ) || ( same == match && j.m_margin > best.m_margin ) )
        {
            best      = j;
            bestHands = hands;
            match     = same;
        }
    }
    const HandsT            &hands = bestHands;
    const doko::Game         game( task.m_rules, hands, 0 );
    const std::vector<Card> &hand = hands[ 0 ];
    setParties( task, game );
    task.m_hand = hand;

    // The counts behind the answer: trumps in each solo, aces and tens.
    auto count = [&]( doko::GameTypeE kind )
    {
        int n = 0;
        for ( const Card &c : hand )
            n += doko::isTrump( c, kind ) ? 1 : 0;
        return n;
    };
    int suitBest = 0;
    int suitAt   = 0;
    for ( int s = 0; s < doko::SuitCount; ++s )
    {
        const int n = count( static_cast<doko::GameTypeE>( static_cast<int>( doko::GameTypeE::SOLO_CLUBS ) + s ) );
        if ( n > suitBest )
        {
            suitBest = n;
            suitAt   = s;
        }
    }
    int aces = 0;
    for ( const Card &c : hand )
        aces += c.m_rank == doko::RankE::ACE || c.m_rank == doko::RankE::TEN ? 1 : 0;
    const std::vector<std::string> counts = { std::to_string( count( doko::GameTypeE::NORMAL ) ),
                                              std::to_string( count( doko::GameTypeE::SOLO_QUEENS ) ),
                                              std::to_string( count( doko::GameTypeE::SOLO_JACKS ) ),
                                              "suit." + std::to_string( suitAt ),
                                              std::to_string( suitBest ),
                                              std::to_string( aces ) };
    StepT                          step   = handStep( hand );
    step.m_text                           = rung.m_aids > 0 ? "s3.hint" : "s3.lead";
    step.m_args                           = counts;
    task.m_steps.push_back( step );

    QuestionT q =
        choiceQuestion( 0, { "s3.none", "s3.queens", "s3.jacks", "s3.suit", "s3.aces" }, best.m_best, "q.s3" );
    auto      ev    = [&]( int a ) { return best.m_tried[ a ] ? signedText( best.m_ev[ a ] ) : std::string( "–" ); };
    const int suit  = static_cast<int>( best.m_suit ) - static_cast<int>( doko::GameTypeE::SOLO_CLUBS );
    q.m_explain     = "why.s3." + std::to_string( best.m_best );
    q.m_explainArgs = { ev( 0 ), ev( 1 ), ev( 2 ), "suit." + std::to_string( suit ), ev( 3 ), ev( 4 ) };
    // {6} to {11}: the counts, {12}: the trumps in the best Farbsolo.
    q.m_explainArgs.insert( q.m_explainArgs.end(), counts.begin(), counts.end() );
    q.m_explainArgs.push_back( std::to_string( count( best.m_suit ) ) );
    task.m_questions.push_back( q );
}

} // namespace

void makePlayTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    task.m_type = TaskTypeE::CARD_PLAY;
    switch ( rung.m_variant )
    {
    case 1: makeSmearTask( task, rung, rng ); return;
    case 2:
        if ( rung.m_estimate )
            makeHiddenEndgame( task, rung, rng );
        else
            makeOpenEndgame( task, rung, rng );
        return;
    case 4: makeLeadTask( task, rung, rng ); return;
    case 5: makeSoloDefenceTask( task, rung, rng ); return;
    case 6: makeDiscardTask( task, rung, rng ); return;
    default: makeSoloTask( task, rung, rng ); return;
    }
}

} // namespace trainer::detail
