/** @file Mistakes.cpp
 *  @brief „Meine Fehler“: keeping the clearly costly cards of the player's own games and asking them again.
 *  @author DokoCount
 */
#include "trainer_core/Mistakes.h"

#include "trainer_core/Explain.h"
#include "trainer_core/Generators.h"

#include "doko_core/Bot.h"
#include "doko_core/Round.h"

#include <algorithm>
#include <cmath>

namespace trainer
{

namespace
{

const char *const KeyPrefix = "mine:"; ///< a task's m_reviewKey is this and the position's number

/** @brief A number of game points with one decimal, "0,4".
 *  @param[in] value the number, not negative
 *  @return the text
 */
std::string tenthsText( double value )
{
    const long tenths = std::max( 0L, std::lround( value * 10.0 ) );
    return std::to_string( tenths / 10 ) + "," + std::to_string( tenths % 10 );
}

/** @brief The text key of the hand step: the normal game, or the kind of solo.
 *  @param[in] game the game
 *  @return "mine.hand", or "mine.hand.solo." and the kind's number (doko::GameTypeE)
 */
std::string handText( const doko::Game &game )
{
    if ( game.contract() != doko::ContractE::SOLO )
        return "mine.hand";
    return "mine.hand.solo." + std::to_string( static_cast<int>( game.type() ) );
}

} // namespace

int storeMistakes( std::vector<MistakeT> &list, const GameReviewT &review, const std::string &round, int today )
{
    if ( round.empty() )
        return 0;
    int next = 1;
    for ( const MistakeT &m : list )
        next = std::max( next, m.m_id + 1 );
    int added = 0;
    for ( const ReviewMoveT &move : review.m_moves ) // the most costly first
    {
        if ( added >= MistakesPerGame || move.m_loss < MistakeLoss )
            break;
        const bool known = std::any_of( list.begin(), list.end(), [&]( const MistakeT &m )
                                        { return m.m_card == move.m_card && m.m_round == round; } );
        if ( known )
            continue;
        MistakeT m;
        m.m_id     = next++;
        m.m_round  = round;
        m.m_card   = move.m_card;
        m.m_played = doko::code( move.m_played );
        m.m_good.push_back( doko::code( move.m_best ) );
        for ( const doko::Card &c : move.m_alsoGood )
            m.m_good.push_back( doko::code( c ) );
        m.m_loss = move.m_loss;
        if ( hasPrinciple( move.m_why ) )
        {
            m.m_why     = move.m_why.m_key;
            m.m_percent = move.m_why.m_percent;
            m.m_suit    = move.m_why.m_suit;
        }
        m.m_day = today;
        list.push_back( m );
        ++added;
    }
    if ( static_cast<int>( list.size() ) > MistakesMax )
        list.erase( list.begin(), list.end() - MistakesMax );
    return added;
}

std::vector<int> dueMistakes( const std::vector<MistakeT> &list, int today )
{
    std::vector<const MistakeT *> due;
    for ( const MistakeT &m : list )
        if ( m.m_rightDay != today )
            due.push_back( &m );
    // The ones not asked for longest first (never asked: first of all); among them the older ones first.
    std::stable_sort( due.begin(), due.end(),
                      []( const MistakeT *a, const MistakeT *b ) { return a->m_askedDay < b->m_askedDay; } );
    std::vector<int> ids;
    for ( const MistakeT *m : due )
        ids.push_back( m->m_id );
    return ids;
}

bool mistakeAnswered( std::vector<MistakeT> &list, int id, bool correct, int today )
{
    const auto it = std::find_if( list.begin(), list.end(), [&]( const MistakeT &m ) { return m.m_id == id; } );
    if ( it == list.end() )
        return false;
    it->m_askedDay = today;
    if ( !correct || it->m_rightDay == today )
        return false;
    it->m_rightDay = today;
    if ( ++it->m_right < MistakeSolved )
        return false;
    list.erase( it );
    return true;
}

std::optional<TaskT> mistakeTask( const MistakeT &mistake, std::uint64_t seed )
{
    doko::Round round;
    if ( !round.load( mistake.m_round ) || !round.m_game || !round.m_game->isOver() )
        return std::nullopt;
    const doko::Game &full = *round.m_game;
    if ( mistake.m_card < 0 || mistake.m_card >= static_cast<int>( full.tricks().size() ) * doko::PlayerCount )
        return std::nullopt;
    const doko::Game game = gameAt( full, mistake.m_card );
    if ( game.isOver() || game.toPlay() != 0 )
        return std::nullopt;

    // The cards of the position: the good ones and the one played must be cards he may play there.
    const std::vector<doko::Card>   legal = detail::distinctLegal( game );
    auto                            allowed = [&]( const std::optional<doko::Card> &c )
    { return c.has_value() && std::find( legal.begin(), legal.end(), *c ) != legal.end(); };
    const std::optional<doko::Card> played = doko::parseCard( mistake.m_played );
    std::vector<doko::Card>         good;
    for ( const std::string &code : mistake.m_good )
    {
        const std::optional<doko::Card> c = doko::parseCard( code );
        if ( !allowed( c ) )
            return std::nullopt;
        if ( std::find( good.begin(), good.end(), *c ) == good.end() )
            good.push_back( *c );
    }
    if ( good.empty() || !allowed( played ) || std::find( good.begin(), good.end(), *played ) != good.end() )
        return std::nullopt;

    // Offered: the good cards (the best first, so that it is among them), the card played then, and others at random.
    std::vector<doko::Card> choices( good.begin(), good.begin() + std::min<size_t>( good.size(), MistakeChoices - 1 ) );
    choices.push_back( *played );
    std::vector<doko::Card> rest;
    for ( const doko::Card &c : legal )
        if ( std::find( good.begin(), good.end(), c ) == good.end() && c != *played )
            rest.push_back( c );
    doko::Rng rng( seed );
    rng.shuffle( rest );
    for ( const doko::Card &c : rest )
        if ( static_cast<int>( choices.size() ) < MistakeChoices )
            choices.push_back( c );
    detail::sortForShow( choices, game );
    int                      mask  = 0;
    int                      first = -1;
    std::vector<std::string> codes;
    for ( size_t i = 0; i < choices.size(); ++i )
    {
        codes.push_back( doko::code( choices[ i ] ) );
        if ( std::find( good.begin(), good.end(), choices[ i ] ) != good.end() )
        {
            mask |= 1 << i;
            first = first < 0 ? static_cast<int>( i ) : first;
        }
    }

    TaskT task;
    task.m_type      = TaskTypeE::CARD_PLAY;
    task.m_lesson    = "mine";
    task.m_seed      = seed;
    task.m_rules     = game.rules();
    task.m_reviewKey = KeyPrefix + std::to_string( mistake.m_id );
    task.m_hand      = game.hand( 0 );
    // The parties as far as he could know them then; -1 where a player's party was still open.
    const doko::PartyView view( game, 0 );
    for ( int p = 0; p < doko::PlayerCount; ++p )
        task.m_parties[ p ] = view.partyOf( p ).has_value() ? static_cast<int>( *view.partyOf( p ) ) : -1;
    task.m_parties[ 0 ]  = static_cast<int>( game.partyOf( 0 ) );
    task.m_partiesShown  = true;
    task.m_counted       = task.m_parties[ 0 ];

    StepT hand  = detail::handStep( game.hand( 0 ) );
    hand.m_text = handText( game );
    hand.m_args = { std::to_string( game.trickIndex() + 1 ), "party." + std::to_string( task.m_parties[ 0 ] ),
                    std::to_string( game.pointsOf( doko::PartyE::RE ) ),
                    std::to_string( game.pointsOf( doko::PartyE::KONTRA ) ),
                    "seat." + std::to_string( std::max( 0, game.declarer() ) ) };
    task.m_steps.push_back( hand );

    StepT sit;
    if ( game.current().m_played == 0 )
        sit = detail::situationStep( "mine.sit.lead", {}, choices );
    else
    {
        doko::Card top;
        const int  ahead = detail::trickLeader( game, top );
        const bool last  = game.current().m_played == doko::PlayerCount - 1;
        sit = detail::situationStep( last ? "mine.sit.last" : "mine.sit.more",
                                     { "seat." + std::to_string( ahead ), "card." + doko::code( top ) }, choices );
    }
    sit.m_view = detail::tableView( game );
    task.m_steps.push_back( sit );

    QuestionT q = detail::choiceQuestion( 1, codes, first, "q.mine" );
    if ( mask != ( 1 << first ) )
    {
        q.m_grade  = GradeE::SET;
        q.m_answer = mask;
    }
    q.m_explain     = "mine.explain";
    q.m_explainArgs = { "card." + doko::code( good.front() ), "card." + mistake.m_played, tenthsText( mistake.m_loss ),
                        mistake.m_why, std::to_string( mistake.m_percent ),
                        "suit." + std::to_string( mistake.m_suit ) };
    task.m_questions.push_back( q );
    return task;
}

std::vector<TaskT> mistakeTasks( std::vector<MistakeT> &list, int today, std::uint64_t seed )
{
    std::vector<TaskT> tasks;
    for ( const int id : dueMistakes( list, today ) )
    {
        if ( static_cast<int>( tasks.size() ) >= MistakeSession )
            break;
        const auto it = std::find_if( list.begin(), list.end(), [&]( const MistakeT &m ) { return m.m_id == id; } );
        if ( it == list.end() )
            continue;
        if ( const std::optional<TaskT> task = mistakeTask( *it, seed++ ) )
            tasks.push_back( *task );
        else
            list.erase( it ); // a position that cannot be read (a round text of another version) is of no use
    }
    return tasks;
}

int mistakeId( const TaskT &task )
{
    const std::string prefix = KeyPrefix;
    if ( task.m_reviewKey.rfind( prefix, 0 ) != 0 || task.m_reviewKey.size() == prefix.size() )
        return -1;
    int id = 0;
    for ( size_t i = prefix.size(); i < task.m_reviewKey.size(); ++i )
    {
        const char c = task.m_reviewKey[ i ];
        if ( c < '0' || c > '9' )
            return -1;
        id = id * 10 + ( c - '0' );
    }
    return id;
}

} // namespace trainer
