/** @file LessonsHand.cpp
 *  @brief The course "Blatt einschätzen" B1 to B8 (PLAN 4b): read a hand, estimate its tricks and chances, decide
 *         on announcements. The truth comes from the rollout against the bots.
 *
 *  Deviation from the plan (noted there): B6 asks again after the first trick, not the third; by TSR 6.2.2 Re or
 *  Kontra is no longer allowed after three tricks.
 *
 *  @author DokoCount
 */
#include "trainer_core/Generators.h"
#include "trainer_core/Tempo.h"

#include "doko_core/Rollout.h"
#include "doko_core/Strong.h"

#include <algorithm>

#include <cmath>

namespace trainer::detail
{

using doko::Card;

namespace
{

constexpr int Rollouts = 160; ///< deals per task: about a tenth of a second on a phone, steady to a few per cent

constexpr int    AnnounceDeals     = 400;  ///< B8: deals for the answer (0.06 s on a PC)
constexpr int    AnnounceLook      = 100;  ///< B8: deals for the quick look whether a hand is clear enough
constexpr double AnnounceLookSlack = 0.15; ///< B8: the quick look may miss the margin by this much
constexpr int    AnnounceTries     = 12;   ///< B8: hands looked at; then the clearest one is taken
constexpr double AnnounceEqual     = 0.1;  ///< B8: options this close to the best count as right too

/** @brief A score as text with one decimal.
 *  @param[in] value the score
 *  @return the text
 */
std::string decimal( double value )
{
    const long tenths = std::lround( value * 10.0 );
    std::string s     = std::to_string( std::labs( tenths ) / 10 ) + "," + std::to_string( std::labs( tenths ) % 10 );
    return value < 0 ? "-" + s : s;
}

/** @brief The rollout's trick counts as the histogram of the task.
 *  @param[in,out] task the task
 *  @param[in] r the rollout
 */
void keepHistogram( TaskT &task, const doko::RolloutT &r )
{
    task.m_histogram = r.m_trickCount;
}

/** @brief A score as text with one decimal and its sign.
 *  @param[in] value the score
 *  @return the text, "+0,4" or "-1,2"
 */
std::string signedDecimal( double value )
{
    return ( std::lround( value * 10.0 ) > 0 ? "+" : "" ) + decimal( value );
}

/** @brief B8, the announcement trainer: a hand before the first card, and the question what to say: nothing, Re
 *         or Kontra, or that with keine 90 (TSR 6.2.2, 6.3.2, 6.3.4: all still in time before the first card). The
 *         truth comes from the rollout; only hands whose best answer is ahead of the next by the rung's margin are
 *         asked (a quick look with few deals first, then the full count).
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty: m_tolerance the margin in tenths of a game point, m_aids the hint
 *  @param[in,out] rng random numbers
 */
void makeAnnounceTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const double need = rung.m_tolerance / 10.0;
    // The margin between the best and the second option.
    auto margin = []( const doko::RolloutT &r )
    {
        std::array<double, 3> ev = { r.m_evPass, r.m_evCall, r.m_evNo90 };
        std::sort( ev.begin(), ev.end() );
        return ev[ 2 ] - ev[ 1 ];
    };
    std::uint64_t  bestSeed   = 0;
    int            bestLeader = 0;
    doko::RolloutT best;
    double         bestMargin = -1.0;
    // Fewer hands and deals on a slow device (Tempo.h).
    const int most = scaled( AnnounceTries, AnnounceTries / 3 ), lookDeals = scaled( AnnounceLook, AnnounceLook / 2 );
    const int fullDeals = scaled( AnnounceDeals, AnnounceDeals / 2 );
    for ( int tries = 0; tries < most && bestMargin < need; ++tries )
    {
        const std::uint64_t seed = normalDeal( task.m_rules, rng );
        const int           lead = rng.below( doko::PlayerCount );
        doko::Rng           deal( seed );
        const doko::Game    game( task.m_rules, doko::dealHands( task.m_rules, deal ), lead );
        const std::uint64_t look = rng.next();
        const std::uint64_t full = rng.next();
        if ( margin( doko::rollout( game, 0, lookDeals, look ) ) < need - AnnounceLookSlack && tries + 1 < most )
            continue;
        const doko::RolloutT r = doko::rollout( game, 0, fullDeals, full );
        if ( margin( r ) > bestMargin )
        {
            bestMargin = margin( r );
            best       = r;
            bestSeed   = seed;
            bestLeader = lead;
        }
    }
    doko::Rng        deal( bestSeed );
    const auto       hands = doko::dealHands( task.m_rules, deal );
    const doko::Game game( task.m_rules, hands, bestLeader );
    setParties( task, game );
    const std::vector<Card> &hand = hands[ 0 ];
    task.m_hand                   = hand;

    // The pattern of the hand: trumps, Dullen, Kreuz-Damen, plain aces, plain suits missing.
    int                 trumps = 0, tens = 0, queens = 0, aces = 0;
    std::array<bool, 3> has    = {};
    for ( const Card &c : hand )
        if ( doko::isTrump( c, doko::GameTypeE::NORMAL ) )
        {
            ++trumps;
            tens += c == Card{ doko::SuitE::HEARTS, doko::RankE::TEN } ? 1 : 0;
            queens += c == Card{ doko::SuitE::CLUBS, doko::RankE::QUEEN } ? 1 : 0;
        }
        else
        {
            has[ static_cast<int>( c.m_suit ) ] = true;
            aces += c.m_rank == doko::RankE::ACE ? 1 : 0;
        }
    const int                      missing = ( has[ 0 ] ? 0 : 1 ) + ( has[ 1 ] ? 0 : 1 ) + ( has[ 2 ] ? 0 : 1 );
    const std::vector<std::string> pattern = { std::to_string( trumps ), std::to_string( tens ), std::to_string( queens ),
                                               std::to_string( aces ), std::to_string( missing ) };
    StepT                          step    = handStep( hand );
    if ( rung.m_aids > 0 )
    {
        step.m_text = "hint.hand";
        step.m_args = pattern;
    }
    task.m_steps.push_back( step );

    const bool        re    = game.partyOf( 0 ) == doko::PartyE::RE;
    const std::string party = "party." + std::to_string( static_cast<int>( game.partyOf( 0 ) ) );
    const std::array<double, 3> ev = { best.m_evPass, best.m_evCall, best.m_evNo90 };
    const double                top = *std::max_element( ev.begin(), ev.end() );
    int                         mask = 0, bestAt = 0;
    for ( int i = 0; i < 3; ++i )
    {
        if ( ev[ i ] >= top - AnnounceEqual )
            mask |= 1 << i;
        if ( ev[ i ] == top )
            bestAt = i;
    }
    QuestionT q = choiceQuestion( 0, { "ann.none", re ? "ann.re" : "ann.kontra", re ? "ann.re_no90" : "ann.kontra_no90" },
                                  bestAt, "q.announce" );
    if ( mask != ( 1 << bestAt ) )
    {
        q.m_grade  = GradeE::SET;
        q.m_answer = mask;
    }
    q.m_explain     = "why.announce";
    q.m_explainArgs = { signedDecimal( ev[ 0 ] ), party, signedDecimal( ev[ 1 ] ), signedDecimal( ev[ 2 ] ) };
    q.m_explainArgs.insert( q.m_explainArgs.end(), pattern.begin(), pattern.end() );
    task.m_questions.push_back( q );
}

constexpr int    MidCallDeals = 300; ///< B9: deals for the answer
constexpr int    MidCallLook  = 80;  ///< B9: deals for the quick look
constexpr double MidCallSlack = 0.2; ///< B9: the quick look may miss the margin by this much
constexpr int    MidCallTries = 14;  ///< B9: positions judged in full at most; then the clearest is taken
constexpr double MidCallEqual = 0.1; ///< B9: options this close to the best count as right too

/** @brief The announcements seat 0 may still make (TSR 6.2.2, 6.3.2, 6.3.4, 6.4.3, 6.4.4; Game::mayCall): nothing,
 *         Re or Kontra, keine 90, keine 60, each only above what his party has said.
 *  @param[in] game the game
 *  @return the levels, NONE first
 */
std::vector<doko::CallE> callOptions( const doko::Game &game )
{
    std::vector<doko::CallE> out  = { doko::CallE::NONE };
    const doko::CallE        said = game.calls( game.partyOf( 0 ) );
    for ( const doko::CallE level : { doko::CallE::PARTY, doko::CallE::NO90, doko::CallE::NO60 } )
        if ( static_cast<int>( level ) > static_cast<int>( said ) && game.mayCall( 0, level ) )
            out.push_back( level );
    return out;
}

/** @brief The lead of the best option over the second.
 *  @param[in] ev the averages
 *  @return the margin (large when there is one option only)
 */
double callMargin( const std::vector<double> &ev )
{
    std::vector<double> sorted = ev;
    std::sort( sorted.begin(), sorted.end() );
    return sorted.size() < 2 ? 99.0 : sorted.back() - sorted[ sorted.size() - 2 ];
}

/** @brief B9, Ansagen im Spiel: a normal bot game after one to three tricks; announce now, and what? The truth is
 *         doko::rolloutCalls from the moment (the unseen cards dealt to fit everything known); only positions whose
 *         best answer is ahead of the next by the rung's margin. Half the tasks look for one where an announcement
 *         is best, else „nichts“ would nearly always be right.
 *  @param[in,out] task the task
 *  @param[in] rung m_length the latest trick (1 to 3 played), m_tolerance the margin in tenths of a game point
 *  @param[in,out] rng random numbers
 */
void makeMidCallTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const double              need = rung.m_tolerance / 10.0;
    const bool                call = rng.chance( 0.5 ); // which kind of answer is to be right
    std::optional<doko::Game> best;
    std::vector<doko::CallE>  bestLevels;
    std::vector<double>       bestEv;
    double                    bestMargin = -1.0;
    bool                      match      = false;
    int                       full       = 0;
    // Fewer positions and deals on a slow device (Tempo.h).
    const int most = scaled( MidCallTries, MidCallTries / 3 ), lookDeals = scaled( MidCallLook, MidCallLook / 2 );
    const int fullDeals = scaled( MidCallDeals, MidCallDeals / 2 );
    for ( int tries = 0; tries < 200 && full < most && !( match && bestMargin >= need ); ++tries )
    {
        const doko::Game game = botGame( task.m_rules, rng );
        const int        k    = 1 + rng.below( std::max( 1, rung.m_length ) );
        if ( static_cast<int>( game.tricks().size() ) <= k )
            continue;
        const doko::Game               moment = replayPrefix( game, k );
        const std::vector<doko::CallE> levels = callOptions( moment );
        if ( levels.size() < 2 )
            continue;
        const std::vector<double> quick = doko::rolloutCalls( moment, 0, levels, lookDeals, rng.next() );
        const bool fits = ( std::max_element( quick.begin(), quick.end() ) != quick.begin() ) == call;
        const std::uint64_t seed = rng.next();
        if ( best && ( callMargin( quick ) < need - MidCallSlack || ( match && !fits ) ) )
            continue;
        ++full;
        const std::vector<double> ev   = doko::rolloutCalls( moment, 0, levels, fullDeals, seed );
        const bool                same = ( std::max_element( ev.begin(), ev.end() ) != ev.begin() ) == call;
        if ( !best || ( same && !match ) || ( same == match && callMargin( ev ) > bestMargin ) )
        {
            best       = moment;
            bestLevels = levels;
            bestEv     = ev;
            bestMargin = callMargin( ev );
            match      = same;
        }
    }
    const doko::Game &game = *best;
    task.m_partiesShown    = false; // what the player knows of the others comes from the tricks
    setParties( task, game );
    task.m_hand = game.dealt( 0 );
    for ( const doko::TrickT &t : game.tricks() )
        task.m_steps.push_back( trickStep( t ) );

    const int         own   = static_cast<int>( game.partyOf( 0 ) );
    const std::string party = "party." + std::to_string( own );
    StepT             hand  = handStep( game.hand( 0 ) );
    hand.m_text             = "b9.hand";
    const int         reSaid     = static_cast<int>( game.calls( doko::PartyE::RE ) );
    const int         kontraSaid = static_cast<int>( game.calls( doko::PartyE::KONTRA ) );
    hand.m_args                  = { std::to_string( game.pointsOf( doko::PartyE::RE ) ),
                                     std::to_string( game.pointsOf( doko::PartyE::KONTRA ) ),
                                     party,
                                     "party.call.0." + std::to_string( reSaid ),
                                     "party.call.1." + std::to_string( kontraSaid ),
                                     std::to_string( game.trickIndex() ) };
    task.m_steps.push_back( hand );

    // The choices: the levels still open, worded for the player's party.
    std::vector<std::string> choices;
    for ( const doko::CallE level : bestLevels )
        choices.push_back( level == doko::CallE::NONE    ? "ann.none"
                           : level == doko::CallE::PARTY ? ( own == 0 ? "ann.re" : "ann.kontra" )
                           : level == doko::CallE::NO90  ? "b9.no90"
                                                         : "b9.no60" );
    const double top    = *std::max_element( bestEv.begin(), bestEv.end() );
    int          mask   = 0;
    int          bestAt = 0;
    for ( size_t i = 0; i < bestEv.size(); ++i )
    {
        if ( bestEv[ i ] >= top - MidCallEqual )
            mask |= 1 << i;
        if ( bestEv[ i ] == top )
            bestAt = static_cast<int>( i );
    }
    QuestionT q = choiceQuestion( static_cast<int>( task.m_steps.size() ) - 1, choices, bestAt, "q.b9" );
    if ( mask != ( 1 << bestAt ) )
    {
        q.m_grade  = GradeE::SET;
        q.m_answer = mask;
    }
    // Why: the average of each option, "–" where it is no longer allowed.
    auto evOf = [&]( doko::CallE level )
    {
        for ( size_t i = 0; i < bestLevels.size(); ++i )
            if ( bestLevels[ i ] == level )
                return signedDecimal( bestEv[ i ] );
        return std::string( "–" );
    };
    q.m_explain     = "why.b9";
    q.m_explainArgs = { evOf( doko::CallE::NONE ), party, evOf( doko::CallE::PARTY ), evOf( doko::CallE::NO90 ),
                        evOf( doko::CallE::NO60 ) };
    task.m_questions.push_back( q );
}

} // namespace

void makeHandTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    if ( rung.m_variant == 8 )
    {
        makeAnnounceTask( task, rung, rng );
        return;
    }
    if ( rung.m_variant == 9 )
    {
        makeMidCallTask( task, rung, rng );
        return;
    }
    // For the solo lesson half the hands are strong in some solo, else "no solo" would nearly always be right.
    std::uint64_t dealSeed = normalDeal( task.m_rules, rng );
    if ( rung.m_variant == 7 && rng.chance( 0.5 ) )
        for ( int tries = 0; tries < 400; ++tries )
        {
            doko::Rng  probe( dealSeed );
            const auto h    = doko::dealHands( task.m_rules, probe );
            int        best = 0;
            for ( const doko::GameTypeE kind : { doko::GameTypeE::SOLO_QUEENS, doko::GameTypeE::SOLO_JACKS,
                                                 doko::GameTypeE::SOLO_CLUBS, doko::GameTypeE::SOLO_HEARTS } )
            {
                int n = 0;
                for ( const Card &c : h[ 0 ] )
                    n += doko::isTrump( c, kind ) ? 1 : 0;
                const bool picture = kind == doko::GameTypeE::SOLO_QUEENS || kind == doko::GameTypeE::SOLO_JACKS;
                best = std::max( best, picture ? n + 2 : n );
            }
            if ( best * 10 >= 7 * task.m_rules.handSize() )
                break;
            dealSeed = normalDeal( task.m_rules, rng );
        }
    doko::Rng  deal( dealSeed );
    const auto hands  = doko::dealHands( task.m_rules, deal );
    doko::Game game( task.m_rules, hands, rng.below( doko::PlayerCount ) );
    setParties( task, game );
    const std::vector<Card> &hand = hands[ 0 ];
    task.m_hand                   = hand;
    task.m_showTable              = rung.m_aids > 0;
    task.m_steps.push_back( handStep( hand ) );
    const doko::GameTypeE type = game.type();
    const std::string     party = "party." + std::to_string( static_cast<int>( game.partyOf( 0 ) ) );

    switch ( rung.m_variant )
    {
    case 1: // read the hand
    {
        int                        trumps = 0, high = 0, aces = 0;
        std::array<bool, 3>        has    = {};
        for ( const Card &c : hand )
        {
            if ( doko::isTrump( c, type ) )
            {
                ++trumps;
                high += doko::strength( c, type ) >= 92 ? 1 : 0;
            }
            else
            {
                has[ static_cast<int>( c.m_suit ) ] = true;
                aces += c.m_rank == doko::RankE::ACE ? 1 : 0;
            }
        }
        const int missing = ( has[ 0 ] ? 0 : 1 ) + ( has[ 1 ] ? 0 : 1 ) + ( has[ 2 ] ? 0 : 1 );
        task.m_questions.push_back( numberQuestion( 0, trumps, "q.hand_trumps" ) );
        task.m_questions.push_back( numberQuestion( 0, high, "q.hand_high" ) );
        task.m_questions.push_back( numberQuestion( 0, aces, "q.hand_aces" ) );
        task.m_questions.push_back( numberQuestion( 0, missing, "q.hand_missing" ) );
        return;
    }
    case 2: // tricks
    {
        const doko::RolloutT r = doko::rollout( game, 0, Rollouts, rng.next() );
        keepHistogram( task, r );
        QuestionT q     = numberQuestion( 0, static_cast<int>( std::lround( r.m_tricks ) ), "q.hand_tricks" );
        q.m_grade       = GradeE::TOLERANCE;
        q.m_tolerance   = rung.m_tolerance;
        q.m_explain     = "why.tricks";
        q.m_explainArgs = { decimal( r.m_tricks ) };
        task.m_questions.push_back( q );
        return;
    }
    case 3: // chances
    {
        const doko::RolloutT r     = doko::rollout( game, 0, Rollouts, rng.next() );
        const int            level = std::min( 4, static_cast<int>( r.m_win * 5.0 ) );
        keepHistogram( task, r );
        QuestionT q   = choiceQuestion( 0, { "chance.0", "chance.1", "chance.2", "chance.3", "chance.4" }, level,
                                        "q.hand_chance", static_cast<int>( game.partyOf( 0 ) ) );
        q.m_grade     = GradeE::TOLERANCE;
        q.m_tolerance = rung.m_tolerance;
        q.m_promptArgs  = { party };
        q.m_explain     = "why.chance";
        q.m_explainArgs = { std::to_string( std::lround( r.m_win * 100.0 ) ) };
        task.m_questions.push_back( q );
        return;
    }
    case 4: // Re or Kontra at the start
    case 6: // ... after the first trick
    {
        doko::Game state = game;
        if ( rung.m_variant == 6 )
        {
            doko::Rng play( rng.next() );
            while ( state.trickIndex() < 1 )
            {
                doko::botCalls( state, doko::BotStyleT(), play );
                state.play( doko::botCard( state, doko::BotStyleT(), play ) );
            }
            for ( const doko::TrickT &t : state.tricks() )
                task.m_steps.push_back( trickStep( t ) );
            task.m_steps.push_back( handStep( state.hand( 0 ) ) );
        }
        const doko::RolloutT r = doko::rollout( state, 0, Rollouts, rng.next() );
        keepHistogram( task, r );
        const bool call = r.m_callLegal && r.m_evCall > r.m_evPass;
        QuestionT  q    = yesNo( static_cast<int>( task.m_steps.size() ) - 1, call, "q.hand_call",
                                 static_cast<int>( game.partyOf( 0 ) ) );
        q.m_promptArgs  = { party };
        q.m_explain     = "why.call";
        q.m_explainArgs = { decimal( r.m_evCall ), decimal( r.m_evPass ) };
        task.m_questions.push_back( q );
        return;
    }
    case 7: // which solo, if any
    {
        static const doko::GameTypeE kinds[] = { doko::GameTypeE::SOLO_QUEENS, doko::GameTypeE::SOLO_JACKS,
                                                 doko::GameTypeE::SOLO_CLUBS,  doko::GameTypeE::SOLO_SPADES,
                                                 doko::GameTypeE::SOLO_HEARTS, doko::GameTypeE::SOLO_DIAMONDS,
                                                 doko::GameTypeE::SOLO_ACES };
        std::vector<double> ev = { doko::rollout( game, 0, Rollouts, rng.next() ).m_evPass };
        for ( const doko::GameTypeE kind : kinds )
            ev.push_back( doko::rolloutSolo( task.m_rules, hand, 0, game.current().m_leader, kind, 80, rng.next() ).m_evPass );
        const double best   = *std::max_element( ev.begin(), ev.end() );
        int          mask   = 0;
        int          bestAt = 0;
        for ( size_t i = 0; i < ev.size(); ++i )
        {
            if ( ev[ i ] >= best - 0.5 )
                mask |= 1 << i; // within half a point of the best counts as right
            if ( ev[ i ] == best )
                bestAt = static_cast<int>( i );
        }
        QuestionT q = choiceQuestion( 0, { "solo.none", "solo.queens", "solo.jacks", "solo.clubs", "solo.spades",
                                           "solo.hearts", "solo.diamonds", "solo.aces" },
                                      mask, "q.hand_solo" );
        q.m_grade       = GradeE::SET;
        q.m_explain     = "why.solo";
        q.m_explainArgs = { q.m_choices[ bestAt ], decimal( best ), decimal( ev[ 0 ] ) };
        task.m_questions.push_back( q );
        return;
    }
    default: // 5: keine 90 together with Re or Kontra, against Re or Kontra alone
    {
        const doko::RolloutT r  = doko::rollout( game, 0, Rollouts, rng.next() );
        keepHistogram( task, r );
        const bool no90 = r.m_no90Legal && r.m_evNo90 > r.m_evCall;
        task.m_steps.push_back( situationStep( "sit.said", { party } ) );
        QuestionT q     = yesNo( 1, no90, "q.hand_no90", static_cast<int>( game.partyOf( 0 ) ) );
        q.m_promptArgs  = { party };
        q.m_explain     = "why.no90";
        q.m_explainArgs = { decimal( r.m_evNo90 ), decimal( r.m_evCall ) };
        task.m_questions.push_back( q );
        return;
    }
    }
}

} // namespace trainer::detail
