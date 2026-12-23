/** @file LessonsParty.cpp
 *  @brief The course "Partner finden" P1 to P4 and the conventions P6 to P9 (PLAN 4b): what the play tells about the parties.
 *  @author DokoCount
 */
#include "trainer_core/Generators.h"

#include <algorithm>

namespace trainer::detail
{

using doko::Card;
using doko::PartyE;

namespace
{

/** @brief P1: after some tricks, who is surely Re, surely Kontra, still open, seen from seat 0.
 *  @param[in,out] task the task
 *  @param[in] full the game
 *  @param[in] tricks how many tricks are shown
 */
void sureSigns( TaskT &task, const doko::Game &full, int tricks )
{
    const doko::Game      now = replayPrefix( full, tricks );
    const doko::PartyView view( now, 0 );
    const int             last = static_cast<int>( task.m_steps.size() ) - 1;
    for ( int p = 1; p < doko::PlayerCount; ++p )
    {
        const std::optional<PartyE> known = view.partyOf( p );
        const int                   truth = !known.has_value() ? 2 : *known == PartyE::RE ? 0 : 1;
        QuestionT q = choiceQuestion( last, { "party.sure_re", "party.sure_kontra", "party.open" }, truth, "q.sure", p );
        q.m_promptArgs = { "seat." + std::to_string( p ) };
        q.m_explain    = "why.sure";
        task.m_questions.push_back( q );
    }
}

} // namespace

namespace
{

/** @brief P6: a lead that is a signal by the DDV conventions (sections 1, 2, 6), or an ordinary lead to compare.
 *  @param[in,out] task the task
 *  @param[in,out] rng random numbers
 *  @return false when the game had no such lead (the caller tries another game)
 */
bool leadSignal( TaskT &task, doko::Rng &rng )
{
    const doko::Game full = botGame( task.m_rules, rng );
    const Card       cq   = { doko::SuitE::CLUBS, doko::RankE::QUEEN };
    const Card       sq   = { doko::SuitE::SPADES, doko::RankE::QUEEN };
    const Card       ht   = { doko::SuitE::HEARTS, doko::RankE::TEN };
    const Card       da   = { doko::SuitE::DIAMONDS, doko::RankE::ACE };
    const Card       dt   = { doko::SuitE::DIAMONDS, doko::RankE::TEN };
    for ( int i = 0; i < 3 && i < static_cast<int>( full.tricks().size() ); ++i )
    {
        const doko::TrickT &t   = full.tricks()[ i ];
        const Card          led = t.m_cards[ 0 ];
        if ( t.m_leader == 0 || !doko::isTrump( led, full.type() ) )
            continue;
        int         meaning = 2; // nothing particular
        std::string why     = "conv.none";
        if ( led == cq || led == sq )
        {
            meaning = 0;
            why     = "conv.1";
        }
        else if ( led == ht && i == 0 )
        {
            meaning = 1;
            why     = "conv.6";
        }
        else if ( ( led == da || led == dt ) && full.calls( PartyE::RE ) != doko::CallE::NONE &&
                  full.partyOf( t.m_leader ) == PartyE::RE )
        {
            meaning = 0;
            why     = "conv.2";
        }
        else if ( rng.chance( 0.6 ) )
            continue; // ordinary leads only now and then
        setParties( task, full );
        task.m_hand = full.dealt( 0 );
        task.m_steps.push_back( handStep( full.dealt( 0 ) ) );
        for ( int k = 0; k <= i; ++k )
            task.m_steps.push_back( trickStep( full.tricks()[ k ] ) );
        QuestionT q = choiceQuestion( static_cast<int>( task.m_steps.size() ) - 1,
                                      { "sig.both_tens", "sig.queen", "sig.nothing" }, meaning, "q.lead_signal" );
        q.m_promptArgs = { "seat." + std::to_string( t.m_leader ), "card." + doko::code( led ) };
        q.m_explain    = why;
        task.m_questions.push_back( q );
        return true;
    }
    return false;
}

/** @brief P7: a card given into the first run of a plain suit, read by the Schmier-Regeln (section 11): Kontra
 *         gives the high cards (tens and kings), Re the small ones.
 *  @param[in,out] task the task
 *  @param[in,out] rng random numbers
 *  @return false when the game had no such card
 */
bool smearSignal( TaskT &task, doko::Rng &rng )
{
    const doko::Game   full = botGame( task.m_rules, rng );
    std::array<int, 4> runs = {};
    for ( size_t i = 0; i < full.tricks().size() && i < 6; ++i )
    {
        const doko::TrickT &t   = full.tricks()[ i ];
        const Card          led = t.m_cards[ 0 ];
        if ( doko::isTrump( led, full.type() ) )
            continue;
        if ( runs[ static_cast<int>( led.m_suit ) ]++ > 0 )
            continue;
        for ( int pos = 1; pos < doko::PlayerCount; ++pos )
        {
            const int  p = t.playerAt( pos );
            const Card c = t.m_cards[ pos ];
            if ( p == 0 || p == t.m_winner || doko::isTrump( c, full.type() ) || c.m_suit != led.m_suit ||
                 c.m_rank == doko::RankE::ACE )
                continue;
            const bool high = c.m_rank == doko::RankE::TEN || c.m_rank == doko::RankE::KING;
            setParties( task, full );
            task.m_hand = full.dealt( 0 );
            task.m_steps.push_back( handStep( full.dealt( 0 ) ) );
            for ( size_t k = 0; k <= i; ++k )
                task.m_steps.push_back( trickStep( full.tricks()[ k ] ) );
            QuestionT q = choiceQuestion( static_cast<int>( task.m_steps.size() ) - 1, { "party.0", "party.1" },
                                          high ? 1 : 0, "q.smear_rule" );
            q.m_promptArgs = { "seat." + std::to_string( p ), "card." + doko::code( c ) };
            q.m_explain    = "conv.11";
            task.m_questions.push_back( q );
            return true;
        }
    }
    return false;
}

/** @brief P9: the first run of Kreuz or Pik, and which party leads the suit again (section 11, doko::followUpSign()).
 *  @param[in,out] task the task
 *  @param[in,out] rng random numbers
 *  @param[in] want the answer looked for: 0 Re, 1 Kontra, 2 no clear sign; -1 any
 *  @param[in] unclear tricks without a clear sign belong to the stage: three choices
 *  @return false when the game had no such trick
 */
bool followSignal( TaskT &task, doko::Rng &rng, int want, bool unclear )
{
    const doko::Game   full = botGame( task.m_rules, rng );
    std::array<int, 4> runs = {};
    for ( size_t i = 0; i < full.tricks().size() && i < 6; ++i )
    {
        const doko::TrickT &t   = full.tricks()[ i ];
        const Card          led = t.m_cards[ 0 ];
        if ( doko::isTrump( led, full.type() ) || runs[ static_cast<int>( led.m_suit ) ]++ > 0 ||
             led.m_suit == doko::SuitE::HEARTS || led.m_rank != doko::RankE::ACE )
            continue;
        const auto count = [&]( doko::RankE rank )
        { return static_cast<int>( std::count( t.m_cards.begin(), t.m_cards.end(), Card{ led.m_suit, rank } ) ); };
        const bool served = std::all_of( t.m_cards.begin(), t.m_cards.end(),
                                         [&]( Card c ) { return c.m_suit == led.m_suit && !doko::isTrump( c, full.type() ); } );
        const int  tens   = count( doko::RankE::TEN );
        const auto dealt  = full.dealt( 0 );
        const bool mine   = std::count( dealt.begin(), dealt.end(), Card{ led.m_suit, doko::RankE::TEN } ) > 0;
        // Not with a ten in the own hand (it says where the tens are), nor where the sum and the tens disagree.
        if ( !served || mine || ( task.m_rules.m_nines && tens == 0 && t.points() >= 29 ) )
            continue;
        const std::optional<PartyE> sign   = doko::followUpSign( t, task.m_rules );
        const int                   answer = !sign ? 2 : *sign == PartyE::RE ? 0 : 1;
        if ( ( want >= 0 && answer != want ) || ( !unclear && answer == 2 ) )
            continue;
        setParties( task, full );
        task.m_hand = dealt;
        task.m_steps.push_back( handStep( dealt ) );
        for ( size_t k = 0; k <= i; ++k )
            task.m_steps.push_back( trickStep( full.tricks()[ k ] ) );
        std::vector<std::string> choices = { "party.0", "party.1" };
        if ( unclear )
            choices.push_back( "follow.none" );
        const std::string suit = "suit." + std::to_string( static_cast<int>( led.m_suit ) );
        QuestionT q = choiceQuestion( static_cast<int>( task.m_steps.size() ) - 1, choices, answer, "q.follow" );
        q.m_promptArgs  = { suit };
        q.m_explain     = answer == 1   ? "conv.follow.kontra"
                          : answer == 0 ? ( tens == 2 ? "conv.follow.re" : "conv.follow.re29" )
                          : tens == 0   ? "conv.follow.ace"
                                        : "conv.follow.one";
        q.m_explainArgs = { suit };
        task.m_questions.push_back( q );
        return true;
    }
    return false;
}

} // namespace

void makePartyTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    if ( rung.m_variant == 9 )
    {
        // The Nachspiel: the answer first, then games until one has such a trick; the rare ones may fail.
        const bool unclear = rung.m_aids == 0;
        const int  want    = rng.below( unclear ? 3 : 2 );
        for ( int tries = 0; tries < 800; ++tries )
            if ( followSignal( task, rng, tries < 400 ? want : -1, unclear ) )
                return;
    }
    else if ( rung.m_variant >= 6 )
    {
        // The conventions: try games until one shows the sign asked for.
        const int kind = rung.m_variant == 8 ? 6 + rng.below( 2 ) : rung.m_variant;
        for ( int tries = 0; tries < 200; ++tries )
        {
            task.m_steps.clear();
            task.m_questions.clear();
            if ( kind == 6 ? leadSignal( task, rng ) : smearSignal( task, rng ) )
                return;
        }
    }
    const doko::Game full = botGame( task.m_rules, rng );
    setParties( task, full );
    task.m_hand = full.dealt( 0 );
    task.m_steps.push_back( handStep( full.dealt( 0 ) ) );
    const int tricks = static_cast<int>( full.tricks().size() );

    if ( task.m_type == TaskTypeE::PARTY_BETS )
    {
        // P4: after every trick a bet on each other player's party.
        const int length = rung.m_length < 0 ? tricks - 1 : std::min( rung.m_length, tricks - 1 );
        for ( int i = 0; i < length; ++i )
        {
            task.m_steps.push_back( trickStep( full.tricks()[ i ] ) );
            const int step = static_cast<int>( task.m_steps.size() ) - 1;
            for ( int p = 1; p < doko::PlayerCount; ++p )
            {
                QuestionT q = choiceQuestion(
                    step, { "bet.0", "bet.1", "bet.2", "bet.3", "bet.4" },
                    full.partyOf( p ) == PartyE::RE ? 4 : 0, "q.bet" );
                q.m_grade      = GradeE::BET;
                q.m_promptArgs = { "seat." + std::to_string( p ) };
                task.m_questions.push_back( q );
            }
        }
        task.m_passShare = 0.7;
        return;
    }

    if ( rung.m_variant == 1 )
    {
        const int shown = std::min( rung.m_length, tricks );
        for ( int i = 0; i < shown; ++i )
            task.m_steps.push_back( trickStep( full.tricks()[ i ] ) );
        sureSigns( task, full, shown );
        return;
    }

    // P2: someone gives points into a trick another takes; P3: someone leads trump or trumps an ace.
    for ( int i = 0; i < tricks - 1; ++i )
    {
        const doko::TrickT &t = full.tricks()[ i ];
        task.m_steps.push_back( trickStep( t ) );
        const int step = static_cast<int>( task.m_steps.size() ) - 1;
        if ( rung.m_variant == 2 )
        {
            for ( int pos = 0; pos < doko::PlayerCount; ++pos )
            {
                const int giver = t.playerAt( pos );
                if ( giver == t.m_winner || giver == 0 || t.m_winner == 0 || doko::points( t.m_cards[ pos ] ) < 10 )
                    continue;
                QuestionT q    = yesNo( step, full.partyOf( giver ) == full.partyOf( t.m_winner ), "q.smear" );
                q.m_promptArgs = { "seat." + std::to_string( giver ), "seat." + std::to_string( t.m_winner ) };
                q.m_explain    = "why.smear";
                task.m_questions.push_back( q );
                return;
            }
        }
        else
        {
            const int  leader     = t.m_leader;
            const bool trumpLead  = i < 3 && leader != 0 && doko::isTrump( t.m_cards[ 0 ], full.type() );
            if ( trumpLead )
            {
                QuestionT q    = yesNo( step, full.partyOf( leader ) == PartyE::RE, "q.trump_lead" );
                q.m_promptArgs = { "seat." + std::to_string( leader ) };
                q.m_explain    = "why.trump_lead";
                task.m_questions.push_back( q );
                return;
            }
        }
        if ( i >= 6 )
            break;
    }
    // No such sign in this game: ask what is sure.
    sureSigns( task, full, static_cast<int>( task.m_steps.size() ) - 1 );
}

} // namespace trainer::detail
