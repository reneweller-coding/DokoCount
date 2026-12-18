/** @file LessonsBasics.cpp
 *  @brief The course „Doppelkopf von null“ (E1 to E5; docs/PLAN_1.4.md section 7, I1): the cards, trump and plain,
 *         following suit, who takes a trick, who plays with whom, and a first game with open cards.
 *
 *  Every answer comes from doko_core: doko::isTrump() and doko::beats() (TSR 2.3.3, 2.3.4), doko::followGroup() and
 *  doko::legalCards() (TSR 5.2.2, 5.2.3), doko::trickWinner() (TSR 5.3.3, with the house rule of the second
 *  Herz-Zehn when it is set), doko::Game::partyOf() (TSR 2.4.4). The deck is that of the settings (without nines by
 *  default).
 *
 *  @author DokoCount
 */
#include "trainer_core/Generators.h"

#include "trainer_core/Basics.h"

#include <algorithm>
#include <optional>

namespace trainer::detail
{

using doko::Card;
using doko::GameTypeE;
using doko::RankE;
using doko::SuitE;

namespace
{

constexpr GameTypeE Normal     = GameTypeE::NORMAL;                       ///< the beginner's game
constexpr Card      HeartTen   = { SuitE::HEARTS, RankE::TEN };           ///< the Dulle
constexpr Card      ClubsQueen = { SuitE::CLUBS, RankE::QUEEN };          ///< the Kreuz-Dame
constexpr Card      Fox        = { SuitE::DIAMONDS, RankE::ACE };         ///< the Karo-Ass

/** @brief The card codes of some cards, for a question's choices.
 *  @param[in] cards the cards
 *  @return their codes in the same order
 */
std::vector<std::string> codesOf( const std::vector<Card> &cards )
{
    std::vector<std::string> out;
    for ( const Card &c : cards )
        out.push_back( doko::code( c ) );
    return out;
}

/** @brief Takes the first card of a pool that fits, out of the pool.
 *  @param[in,out] pool the cards left (the deck's copies, shuffled)
 *  @param[in] fits what the card must be
 *  @return the card, or nothing when none fits
 */
template <typename FitsT>
std::optional<Card> take( std::vector<Card> &pool, FitsT fits )
{
    for ( size_t i = 0; i < pool.size(); ++i )
        if ( fits( pool[ i ] ) )
        {
            const Card c = pool[ i ];
            pool.erase( pool.begin() + static_cast<std::ptrdiff_t>( i ) );
            return c;
        }
    return std::nullopt;
}

/** @brief A shuffled copy of the deck in use.
 *  @param[in] rules the deck
 *  @param[in,out] rng random numbers
 *  @return every card as often as the deck has it
 */
std::vector<Card> shuffledDeck( const doko::RulesT &rules, doko::Rng &rng )
{
    std::vector<Card> deck = doko::makeDeck( rules.m_nines );
    rng.shuffle( deck );
    return deck;
}

/** @brief E1, the cards' names: four cards, one named; two of the others share its suit or its rank.
 *  @param[in,out] task the task
 *  @param[in,out] rng random numbers
 */
void findCard( TaskT &task, doko::Rng &rng )
{
    std::vector<Card> pool   = shuffledDeck( task.m_rules, rng );
    const Card        target = pool.front();
    std::vector<Card> cards  = { target };
    auto fresh = [&]( const Card &c ) { return std::find( cards.begin(), cards.end(), c ) == cards.end(); };
    // One of the same rank in another suit, one of the same suit with another rank, then any.
    auto sameRank = [&]( const Card &x ) { return x.m_rank == target.m_rank && fresh( x ); };
    auto sameSuit = [&]( const Card &x ) { return x.m_suit == target.m_suit && fresh( x ); };
    if ( const std::optional<Card> c = take( pool, sameRank ) )
        cards.push_back( *c );
    if ( const std::optional<Card> c = take( pool, sameSuit ) )
        cards.push_back( *c );
    while ( cards.size() < 4 )
        if ( const std::optional<Card> c = take( pool, fresh ) )
            cards.push_back( *c );
    rng.shuffle( cards );
    const int index = static_cast<int>( std::find( cards.begin(), cards.end(), target ) - cards.begin() );
    task.m_steps.push_back( { StepKindE::CARDS, cards } );
    QuestionT q     = choiceQuestion( 0, codesOf( cards ), index, "q.e1.find" );
    q.m_promptArgs  = { "acc." + doko::code( target ) }; // „Tippe den Kreuz-Buben an.“
    q.m_explain     = "why.e1.find";
    q.m_explainArgs = { "card." + doko::code( target ), "e.sign." + std::to_string( static_cast<int>( target.m_suit ) ),
                        "e.index." + std::to_string( static_cast<int>( target.m_rank ) ) };
    task.m_questions.push_back( q );
}

/** @brief E1, trump or plain: one card; half of them trumps (TSR 2.3.4).
 *  @param[in,out] task the task
 *  @param[in,out] rng random numbers
 */
void trumpOrPlain( TaskT &task, doko::Rng &rng )
{
    std::vector<Card> pool  = shuffledDeck( task.m_rules, rng );
    const bool        trump = rng.chance( 0.5 );
    const Card card = *take( pool, [&]( const Card &c ) { return doko::isTrump( c, Normal ) == trump; } );
    task.m_steps.push_back( { StepKindE::CARDS, { card } } );
    QuestionT q    = choiceQuestion( 0, { "e.trump", "e.plain" }, trump ? 0 : 1, "q.e1.trump" );
    q.m_promptArgs = { "the." + doko::code( card ) };
    if ( card == HeartTen )
        q.m_explain = "why.e1.dulle";
    else if ( trump )
        q.m_explain = card.m_suit == SuitE::DIAMONDS && card.m_rank != RankE::QUEEN && card.m_rank != RankE::JACK
                          ? "why.e1.trump_karo"
                          : "why.e1.trump_pic";
    else
        q.m_explain = card.m_suit == SuitE::HEARTS ? "why.e1.plain_heart" : "why.e1.plain";
    task.m_questions.push_back( q );
}

/** @brief E1, the higher card: two trumps of different kinds, or a trump and a plain card (TSR 2.3.3, 2.3.4).
 *  @param[in,out] task the task
 *  @param[in,out] rng random numbers
 */
void higherCard( TaskT &task, doko::Rng &rng )
{
    task.m_type                    = TaskTypeE::TRUMP_HIGHER;
    const std::vector<Card> trumps = doko::trumpOrder( Normal, task.m_rules );
    const bool              both   = rng.chance( 0.7 );
    Card                    a      = trumps[ rng.below( static_cast<int>( trumps.size() ) ) ];
    Card                    b      = a;
    if ( both )
        while ( b == a )
            b = trumps[ rng.below( static_cast<int>( trumps.size() ) ) ];
    else
    {
        std::vector<Card> pool = shuffledDeck( task.m_rules, rng );
        b = *take( pool, []( const Card &c ) { return !doko::isTrump( c, Normal ); } );
        if ( rng.chance( 0.5 ) )
            std::swap( a, b );
    }
    // Two different cards: the higher one is the one that would take the other (no copy, no Schweine).
    const int higher = doko::beats( b, a, Normal, task.m_rules ) ? 1 : 0;
    const Card win = higher == 1 ? b : a, lose = higher == 1 ? a : b;
    task.m_steps.push_back( { StepKindE::CARDS, { a, b } } );
    QuestionT q = choiceQuestion( 0, { doko::code( a ), doko::code( b ) }, higher, "q.e1.higher" );
    if ( both )
    {
        q.m_explain     = "why.e1.higher";
        q.m_explainArgs = { "the." + doko::code( win ), "the." + doko::code( lose ),
                            task.m_rules.m_nines ? "e.order9" : "e.order" };
    }
    else
    {
        q.m_explain     = "why.e1.trump_beats";
        q.m_explainArgs = { "the." + doko::code( win ), "the." + doko::code( lose ) };
    }
    task.m_questions.push_back( q );
}

/** @brief E2, what is asked for: one card led, which group must follow (TSR 2.3.4, 5.2.2).
 *  @param[in,out] task the task
 *  @param[in,out] rng random numbers
 */
void askedFor( TaskT &task, doko::Rng &rng )
{
    std::vector<Card> pool  = shuffledDeck( task.m_rules, rng );
    const bool        trump = rng.chance( 0.55 );
    const Card card  = *take( pool, [&]( const Card &c ) { return doko::isTrump( c, Normal ) == trump; } );
    const int  group = doko::followGroup( card, Normal );
    task.m_steps.push_back( { StepKindE::CARDS, { card } } );
    QuestionT q = choiceQuestion( 0, { "suit.0", "suit.1", "suit.2", "suit.4" }, group == doko::TrumpGroup ? 3 : group,
                                  "q.e2.asked" );
    q.m_promptArgs = { "the." + doko::code( card ) };
    if ( !trump )
        q.m_explain = "why.e2.plain";
    else if ( card.m_suit == SuitE::DIAMONDS && card.m_rank != RankE::QUEEN && card.m_rank != RankE::JACK )
        q.m_explain = "why.e2.trump_karo";
    else
        q.m_explain = "why.e2.trump_pic";
    q.m_explainArgs = { "the." + doko::code( card ), "suit." + std::to_string( trump ? static_cast<int>( card.m_suit )
                                                                                     : group ) };
    task.m_questions.push_back( q );
}

/** One moment of a bot game: seat 0 is to add a card to a running trick. */
struct MomentT
{
    std::vector<Card> m_hand;       ///< the cards seat 0 holds
    std::vector<Card> m_trick;      ///< the trick so far
    int               m_leader = 0; ///< who led it
};

/** @brief E2, which cards may be played: a moment of a bot game, the hand (or a part of it) to mark; two in five
 *         times the player cannot follow (TSR 5.2.2, 5.2.3).
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty (m_length: the most cards of the hand shown)
 *  @param[in,out] rng random numbers
 */
void mayPlay( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const bool free = rng.chance( 0.4 );
    MomentT    pick;
    bool       found = false;
    for ( int attempt = 0; !found; ++attempt )
    {
        const std::uint64_t seed = normalDeal( task.m_rules, rng );
        doko::Rng           deal( seed );
        doko::Game          game( task.m_rules, doko::dealHands( task.m_rules, deal ),
                                  static_cast<int>( seed % doko::PlayerCount ) );
        doko::Rng           bots( seed ^ 0xE2ull );
        std::vector<MomentT> moments;
        while ( !game.isOver() )
        {
            const doko::TrickT &t = game.current();
            if ( game.toPlay() == 0 && t.m_played > 0 )
            {
                MomentT m;
                m.m_hand   = game.hand( 0 );
                m.m_trick  = { t.m_cards.begin(), t.m_cards.begin() + t.m_played };
                m.m_leader = t.m_leader;
                const int  group = doko::followGroup( m.m_trick.front(), Normal );
                auto       ok    = [&]( const Card &c ) { return doko::followGroup( c, Normal ) == group; };
                const bool has   = std::any_of( m.m_hand.begin(), m.m_hand.end(), ok );
                // At least two cards to choose from, and the kind of moment wanted (after 20 games any will do).
                if ( m.m_hand.size() >= 2 && ( !has == free || attempt >= 20 ) )
                    moments.push_back( m );
            }
            game.play( doko::botCard( game, doko::BotStyleT(), bots ) );
        }
        if ( !moments.empty() )
        {
            pick  = moments[ rng.below( static_cast<int>( moments.size() ) ) ];
            found = true;
        }
    }
    const Card led   = pick.m_trick.front();
    const int  group = doko::followGroup( led, Normal );
    std::vector<Card> hand = pick.m_hand;
    if ( static_cast<int>( hand.size() ) > rung.m_length )
    {
        // A part of the hand: one to three cards that follow (when there are), the rest of the others.
        std::vector<Card> follow, other;
        for ( const Card &c : hand )
            ( doko::followGroup( c, Normal ) == group ? follow : other ).push_back( c );
        rng.shuffle( follow );
        rng.shuffle( other );
        std::vector<Card> part;
        const int         most = std::min<int>( 3, static_cast<int>( follow.size() ) );
        const int         want = follow.empty() ? 0 : 1 + rng.below( most );
        part.insert( part.end(), follow.begin(), follow.begin() + want );
        for ( size_t i = 0; static_cast<int>( part.size() ) < rung.m_length && i < other.size(); ++i )
            part.push_back( other[ i ] );
        for ( size_t i = want; static_cast<int>( part.size() ) < rung.m_length && i < follow.size(); ++i )
            part.push_back( follow[ i ] );
        hand = part;
    }
    hand = sortHand( hand, Normal );
    const std::vector<Card> legal = doko::legalCards( hand, &led, Normal );

    // The card led also as the step's card: its words then stand under the question.
    StepT s = situationStep( "sit.e2.led", { "seat." + std::to_string( pick.m_leader ), "the." + doko::code( led ) },
                             { led } );
    s.m_view.m_shown  = true;
    s.m_view.m_trick  = pick.m_trick;
    s.m_view.m_leader = pick.m_leader;
    s.m_view.m_noParties = true;
    task.m_steps.push_back( s );
    QuestionT q = choiceQuestion( 0, codesOf( hand ), 0, "q.e2.may" );
    q.m_kind    = AnswerE::GRID;
    q.m_answer  = 0;
    for ( size_t i = 0; i < hand.size(); ++i )
        if ( std::find( legal.begin(), legal.end(), hand[ i ] ) != legal.end() )
            q.m_answer |= 1 << i;
    const WhyT why  = followWhy( hand, &led, Normal );
    q.m_explain     = why.m_key;
    q.m_explainArgs = why.m_args;
    task.m_questions.push_back( q );
}

/** @brief E3, a trick to judge, built for its kind: everybody follows (a plain suit or trump), a plain suit is
 *         trumped or thrown off, or the same card lies twice in it (the Dullen among them).
 *  @param[in] rules the deck
 *  @param[in] kind 0 all follow, 1 trumped or thrown off, 2 the same card twice
 *  @param[in,out] rng random numbers
 *  @return the four cards in the order they were played
 */
std::array<Card, doko::PlayerCount> buildTrick( const doko::RulesT &rules, int kind, doko::Rng &rng )
{
    std::vector<Card>                   pool = shuffledDeck( rules, rng );
    std::array<Card, doko::PlayerCount> cards{};
    const int                           suit = rng.below( 3 );
    auto plainOf = []( int s )
    { return [s]( const Card &c ) { return !doko::isTrump( c, Normal ) && static_cast<int>( c.m_suit ) == s; }; };
    auto isTrumpF = []( const Card &c ) { return doko::isTrump( c, Normal ); };
    auto offSuit  = [&]( const Card &c )
    { return !doko::isTrump( c, Normal ) && static_cast<int>( c.m_suit ) != suit; };
    if ( kind == 0 )
    {
        const bool trump = rng.chance( 0.5 );
        for ( Card &c : cards )
            c = trump ? *take( pool, isTrumpF ) : *take( pool, plainOf( suit ) );
        return cards;
    }
    if ( kind == 1 )
    {
        cards[ 0 ]   = *take( pool, plainOf( suit ) );
        bool  anyOff = false;
        for ( int i = 1; i < doko::PlayerCount; ++i )
        {
            const int r = rng.below( 3 );
            std::optional<Card> c;
            if ( r == 0 )
                c = take( pool, plainOf( suit ) );
            if ( !c && r == 2 )
                c = take( pool, offSuit );
            if ( !c )
                c = take( pool, isTrumpF );
            anyOff = anyOff || doko::followGroup( *c, Normal ) != suit;
            cards[ i ] = *c;
        }
        if ( !anyOff )
            cards[ 1 + rng.below( 3 ) ] = *take( pool, isTrumpF );
        return cards;
    }
    // The same card twice, the highest in the trick: the Dullen, another trump, or a plain Ass in its own suit.
    const int what = rng.below( 10 );
    Card      twin = HeartTen;
    if ( what >= 3 && what < 7 )
    {
        const std::vector<Card> trumps = doko::trumpOrder( Normal, rules );
        twin = trumps[ 1 + rng.below( static_cast<int>( trumps.size() ) - 2 ) ];
    }
    else if ( what >= 7 )
        twin = { static_cast<SuitE>( suit ), RankE::ACE };
    take( pool, [&]( const Card &c ) { return c == twin; } );
    take( pool, [&]( const Card &c ) { return c == twin; } );
    const bool trump = doko::isTrump( twin, Normal );
    // Below the twins: lower trumps or any plain card for a trump; the twins' suit or other plain cards for an Ass.
    auto lower = [&]( const Card &c )
    {
        if ( trump )
            return !doko::isTrump( c, Normal ) || doko::strength( c, Normal ) < doko::strength( twin, Normal );
        return !doko::isTrump( c, Normal ) && !( c == twin );
    };
    int first  = rng.below( 3 );
    int second = first + 1 + rng.below( 3 - first );
    if ( !trump )
        first = 0; // a plain Ass wins only in its own suit led
    if ( second <= first )
        second = first + 1;
    for ( int i = 0; i < doko::PlayerCount; ++i )
    {
        if ( i == first || i == second )
            cards[ i ] = twin;
        else
            cards[ i ] = *take( pool, lower );
    }
    return cards;
}

/** @brief E3, who takes the trick: the cards in a row in the order played (TSR 5.3.3; the second Herz-Zehn after
 *         the settings).
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty (m_variant 7 all follow, 8 trumped or thrown off, 9 mixed with the same card twice)
 *  @param[in,out] rng random numbers
 */
void whoTakes( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    task.m_type = TaskTypeE::WHO_TAKES;
    const int kind = rung.m_variant == 7 ? 0 : rung.m_variant == 8 ? 1 : rng.below( 3 );
    // A trick in the beginner's game: no Schweine in force.
    doko::RulesT rules  = task.m_rules;
    rules.m_swinesLive  = false;
    const std::array<Card, doko::PlayerCount> cards = buildTrick( rules, kind, rng );
    const int  winner = doko::trickWinner( cards, Normal, rules );
    const std::vector<Card> row( cards.begin(), cards.end() );
    task.m_steps.push_back( { StepKindE::CARDS, row } );
    QuestionT q     = choiceQuestion( 0, codesOf( row ), winner, "q.who_takes" );
    const WhyT why  = trickWhy( cards, Normal, rules );
    q.m_explain     = why.m_key;
    q.m_explainArgs = why.m_args;
    task.m_questions.push_back( q );
}

/** @brief E4, the own party from the hand: with a Kreuz-Dame Re, without Kontra (TSR 2.4.4).
 *  @param[in,out] task the task
 *  @param[in,out] rng random numbers
 */
void ownParty( TaskT &task, doko::Rng &rng )
{
    const std::uint64_t seed = normalDeal( task.m_rules, rng );
    doko::Rng           deal( seed );
    const doko::Game    game( task.m_rules, doko::dealHands( task.m_rules, deal ), 0 );
    setParties( task, game );
    task.m_partiesShown = false;
    const std::vector<Card> hand = sortHand( game.hand( 0 ), Normal );
    task.m_steps.push_back( handStep( hand ) );
    const bool re = game.partyOf( 0 ) == doko::PartyE::RE;
    QuestionT  q  = choiceQuestion( 0, { "party.0", "party.1" }, re ? 0 : 1, "q.e4.party" );
    q.m_explain   = re ? "why.e4.re" : "why.e4.kontra";
    task.m_questions.push_back( q );
}

/** @brief E4, the partner: the hand, then one to m_length tricks of a bot game; who plays with the player, as far as
 *         the Kreuz-Damen tell (else „noch offen“). About half of the tasks have a partner that is sure.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty (m_length: the most tricks shown)
 *  @param[in,out] rng random numbers
 */
void partner( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const bool wantSure = rng.chance( 0.55 );
    for ( int attempt = 0;; ++attempt )
    {
        const doko::Game game   = botGame( task.m_rules, rng );
        const int        tricks = 1 + rng.below( std::max( 1, rung.m_length ) );
        const std::vector<doko::TrickT> seen( game.tricks().begin(), game.tricks().begin() + tricks );
        const QueensT    tell   = queensTell( game.dealt( 0 ), seen );
        if ( ( tell.m_partner >= 0 ) != wantSure && attempt < 40 )
            continue;
        setParties( task, game );
        task.m_partiesShown = false;
        task.m_hand         = game.dealt( 0 );
        task.m_steps.push_back( handStep( sortHand( game.dealt( 0 ), Normal ) ) );
        for ( const doko::TrickT &t : seen )
        {
            StepT s      = trickStep( t );
            s.m_showSide = false;
            task.m_steps.push_back( s );
        }
        const int last = static_cast<int>( task.m_steps.size() ) - 1;
        QuestionT q    = choiceQuestion( last, { "seat.1", "seat.2", "seat.3", "party.open" },
                                         tell.m_partner >= 0 ? tell.m_partner - 1 : 3, "q.e4.partner" );
        auto      seat = []( int s ) { return "seat." + std::to_string( s ); };
        if ( tell.m_re )
        {
            q.m_explain = tell.m_partner >= 0 ? "why.e4.partner_re" : "why.e4.open_re";
            if ( tell.m_partner >= 0 )
                q.m_explainArgs = { seat( tell.m_partner ) };
        }
        else if ( tell.m_partner >= 0 )
        {
            q.m_explain     = "why.e4.partner_kontra";
            q.m_explainArgs = { seat( tell.m_partner ), seat( tell.m_shown[ 0 ] ), seat( tell.m_shown[ 1 ] ) };
        }
        else if ( !tell.m_shown.empty() )
        {
            q.m_explain     = "why.e4.open_kontra1";
            q.m_explainArgs = { seat( tell.m_shown[ 0 ] ) };
        }
        else
            q.m_explain = "why.e4.open_kontra0";
        task.m_questions.push_back( q );
        return;
    }
}

} // namespace

void makeBasicsTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    task.m_showTable = rung.m_aids > 0; // E1: the order of the trumps at the foot
    switch ( rung.m_variant )
    {
    case 1: findCard( task, rng ); break;
    case 2: trumpOrPlain( task, rng ); break;
    case 3: higherCard( task, rng ); break;
    case 4:
        if ( rng.chance( 0.5 ) )
            trumpOrPlain( task, rng );
        else
            higherCard( task, rng );
        break;
    case 5: askedFor( task, rng ); break;
    case 6: mayPlay( task, rung, rng ); break;
    case 7:
    case 8:
    case 9: whoTakes( task, rung, rng ); break;
    case 10: ownParty( task, rng ); break;
    case 11: partner( task, rung, rng ); break;
    default:
        if ( rng.chance( 0.4 ) )
            ownParty( task, rng );
        else
            partner( task, rung, rng );
        break;
    }
}

void makeOpenGame( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    task.m_type   = TaskTypeE::PLAY;
    task.m_play   = true;
    task.m_open   = true;
    task.m_guided = true;
    task.m_aids   = rung.m_aids; // 1: which cards may be played is said at every turn
    // A normal game without a wedding and without Schweine: the guided game shows the plain rules.
    for ( ;; )
    {
        const std::uint64_t seed = normalDeal( task.m_rules, rng );
        doko::Rng           deal( seed );
        const auto          hands = doko::dealHands( task.m_rules, deal );
        bool                twin  = false;
        for ( const auto &h : hands )
            twin = twin || std::count( h.begin(), h.end(), Fox ) == 2;
        if ( twin && task.m_rules.m_swines )
            continue;
        task.m_dealSeed = seed;
        for ( int p = 0; p < doko::PlayerCount; ++p )
            task.m_parties[ p ] = std::count( hands[ p ].begin(), hands[ p ].end(), ClubsQueen ) > 0 ? 0 : 1;
        break;
    }
    // Who takes a trick, three times; at the end who has won. No counting: the Augen stand on the table.
    const int tricks = task.m_rules.trickCount();
    for ( const int t : { 2, tricks / 2, tricks - 2 } )
    {
        QuestionT q    = choiceQuestion( t, { "seat.0", "seat.1", "seat.2", "seat.3" }, 0, "q.e5.took" );
        q.m_promptArgs = { std::to_string( t + 1 ) };
        q.m_compute    = "trick_winner";
        task.m_questions.push_back( q );
    }
    QuestionT q = choiceQuestion( tricks - 1, { "party.0", "party.1" }, 0, "q.e5.won" );
    q.m_compute = "winner_party";
    task.m_questions.push_back( q );
    task.m_passShare = 0.75;
}

} // namespace trainer::detail
