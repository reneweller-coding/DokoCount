/** @file Round.cpp
 *  @brief A round of free games: dealer, reservations, levels, moves, the tournament list (TSR 4.1 to 4.3, 8.5, 8.6).
 *  @author DokoCount
 */
#include "doko_core/Round.h"

#include "doko_core/Bot.h"
#include "doko_core/Rollout.h"
#include "doko_core/Strong.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace doko
{

namespace
{

/** The solos in the order they are tried. */
const GameTypeE SoloKinds[] = { GameTypeE::SOLO_QUEENS, GameTypeE::SOLO_JACKS,    GameTypeE::SOLO_CLUBS,
                                GameTypeE::SOLO_SPADES, GameTypeE::SOLO_HEARTS,   GameTypeE::SOLO_DIAMONDS,
                                GameTypeE::SOLO_ACES };

} // namespace

int levelSamples( int level )
{
    // Level 3 had 30: 60 gave +0.12 game points per game in the arena (11.12.2026); the device budget caps them.
    static const int samples[ LevelCount ] = { 0, 0, 8, 60, 150 };
    return samples[ std::clamp( level, 0, LevelCount - 1 ) ];
}

int levelRating( int level )
{
    static const int ratings[ LevelCount ] = { 800, 1000, 1150, 1300, 1400 };
    return ratings[ std::clamp( level, 0, LevelCount - 1 ) ];
}

double updateRating( double rating, int level, double result )
{
    const double expected = 1.0 / ( 1.0 + std::pow( 10.0, ( levelRating( level ) - rating ) / 400.0 ) );
    return rating + 20.0 * ( result - expected );
}

const CharacterT &character( int index )
{
    // Invented people (DokoCount has no real persons). Calls: bold below 0, careful above; solos likewise.
    static const CharacterT cast[ CharacterCount ] = {
        { "greta", -0.2, 1.0, 1, false, 0.0 },   // sagt gern an
        { "anton", 0.3, 0.6, 0, false, 0.0 },    // vorsichtig mit Ansagen
        { "ilse", 0.0, 1.0, 0, true, 0.0 },      // zieht gern Trumpf
        { "bruno", 0.0, 1.0, 0, false, -0.3 },   // spielt gern Solo
        { "frieda", 0.0, 1.0, 0, false, 0.0 },   // spielt nach Lehrbuch
        { "konrad", 0.2, 0.7, 0, true, 0.0 },    // vorsichtig, zieht Trumpf
        { "wilma", -0.2, 1.0, 1, false, -0.3 },  // wagemutig: Ansagen und Soli
        { "henning", 0.1, 0.9, 0, false, 0.4 },  // spielt selten ein Solo
    };
    return cast[ std::clamp( index, 0, CharacterCount - 1 ) ];
}

Card beginnerCard( const Game &game, Rng &rng, bool typical )
{
    BotStyleT style;
    style.m_conventions = false;
    if ( !rng.chance( 0.25 ) )
        return botCard( game, style, rng );
    const std::vector<Card> legal = game.legal();
    if ( !typical )
        return legal[ rng.below( static_cast<int>( legal.size() ) ) ];
    // A slip beginners really make: the highest trump where a small one would do, or a full card given away.
    const GameTypeE type = game.type();
    const Card     *high = nullptr; // the strongest trump
    const Card     *full = nullptr; // the plain card with the most Augen
    for ( const Card &c : legal )
        if ( isTrump( c, type ) )
        {
            if ( !high || strength( c, type ) > strength( *high, type ) )
                high = &c;
        }
        else if ( !full || points( c ) > points( *full ) )
            full = &c;
    if ( game.current().m_played == 0 )
    {
        // On lead: a bare ten or king rather than an ace, else the top trump.
        const Card *lead = nullptr;
        for ( const Card &c : legal )
            if ( !isTrump( c, type ) && c.m_rank != RankE::ACE && ( !lead || points( c ) > points( *lead ) ) )
                lead = &c;
        return lead ? *lead : high ? *high : legal.front();
    }
    if ( high && full )
        return rng.chance( 0.5 ) ? *high : *full;
    return high ? *high : full ? *full : legal.front();
}

Card levelCard( const Game &game, int level, std::uint64_t seed, int samples, int who )
{
    const int own = levelSamples( level );
    if ( own > 0 )
    {
        StrongOptionsT options;
        options.m_miss = ReadMiss;
        if ( who >= 0 && character( who ).m_pullTrumps )
            options.m_trumpLead = 3.0; // about 0.08 game points: a trump lead wins near ties
        return strongCard( game, samples > 0 ? std::min( samples, own ) : own, seed, options );
    }
    Rng       rng( seed );
    BotStyleT style;
    style.m_pullTrumps = who >= 0 && character( who ).m_pullTrumps;
    if ( level == 0 )
    {
        // The beginner: no conventions, and now and then a typical slip.
        return beginnerCard( game, rng, true );
    }
    return botCard( game, style, rng );
}

void levelCalls( Game &game, int level, std::uint64_t seed, int who )
{
    if ( levelSamples( level ) > 0 )
    {
        strongCalls( game, seed, who >= 0 ? character( who ).m_callBias : 0.0 );
        return;
    }
    Rng       rng( seed );
    BotStyleT style;
    if ( who >= 0 )
    {
        style.m_callChance = character( who ).m_callChance;
        style.m_callEase   = character( who ).m_callEase;
    }
    if ( level == 0 )
    {
        style.m_callChance  = 0.3;
        style.m_conventions = false;
    }
    botCalls( game, style, rng );
}

bool chooseSolo( const RulesT &rules, const std::vector<Card> &hand, int seat, int leader, std::uint64_t seed,
                 bool forced, GameTypeE &type, double margin )
{
    if ( !forced )
        return bestSolo( rules, hand, seat, leader, seed, type, margin );
    // A forced solo: the best of all kinds, even if it loses.
    double best = -1e9;
    for ( const GameTypeE kind : SoloKinds )
    {
        const RolloutT r = rolloutSolo( rules, hand, seat, leader, kind, 40, seed );
        if ( r.m_evPass > best )
        {
            best = r.m_evPass;
            type = kind;
        }
    }
    return true;
}

void Round::deal( const RulesT &rules, std::uint64_t seed )
{
    if ( !m_dealAgain )
        m_dealer = ( m_dealer + 1 ) % PlayerCount;
    m_dealAgain = false;
    m_rules     = rules;
    m_seed      = seed;
    Rng rng( seed );
    m_hands = dealHands( rules, rng );
    m_setup = SetupT();
    m_moves.clear();
    m_game.reset();
    m_written  = false;
    m_undos    = 0;
    m_tips     = 0;
    m_practice = false;
    m_other    = OtherT();
}

int Round::presented() const
{
    if ( !m_tournament )
        return -1;
    int missing = 0;
    for ( const bool done : m_soloDone )
        missing += done ? 0 : 1;
    if ( missing == 0 || missing < TournamentGames - m_games )
        return -1;
    // TSR 4.2.3: the player missing it who sits next left of the dealer.
    for ( int k = 1; k <= PlayerCount; ++k )
    {
        const int seat = ( m_dealer + k ) % PlayerCount;
        if ( !m_soloDone[ seat ] )
            return seat;
    }
    return -1;
}

void Round::begin( ReserveE reserve, GameTypeE type, std::uint64_t seed )
{
    const int shown = presented();
    // Each seat's wish, from the left of the dealer.
    struct WishT
    {
        int       m_seat = -1;                  ///< who
        GameTypeE m_type = GameTypeE::NORMAL;   ///< the solo
        bool      m_duty = false;               ///< a Pflichtsolo
    };
    std::vector<WishT> wishes;
    for ( int k = 0; k < PlayerCount; ++k )
    {
        const int seat = ( leftOfDealer() + k ) % PlayerCount;
        WishT     w;
        w.m_seat = seat;
        w.m_duty = owesSolo( seat );
        if ( shown >= 0 && seat != shown )
            continue; // TSR 4.1.9: no reservations when a Pflichtsolo is forced
        if ( seat == 0 )
        {
            if ( reserve == ReserveE::SOLO )
                w.m_type = type;
            else if ( seat == shown )
                chooseSolo( m_rules, m_hands[ 0 ], 0, 0, seed, true, w.m_type );
            else
                continue;
        }
        else if ( seat == shown )
            chooseSolo( m_rules, m_hands[ seat ], seat, seat, seed + seat, true, w.m_type );
        else if ( levelSamples( m_level ) <= 0 ||
                  !chooseSolo( m_rules, m_hands[ seat ], seat, w.m_duty ? seat : leftOfDealer(), seed + seat, false,
                               w.m_type, 0.5 + character( characterAt( seat ) ).m_soloBias ) )
            continue;
        wishes.push_back( w );
    }
    // TSR 4.1.5 to 4.1.7: the first Pflichtsolo, else the first Lustsolo.
    auto chosen = std::find_if( wishes.begin(), wishes.end(), []( const WishT &w ) { return w.m_duty; } );
    if ( chosen == wishes.end() && !wishes.empty() )
        chosen = wishes.begin();
    m_setup = SetupT();
    if ( chosen != wishes.end() )
    {
        m_setup.m_kind    = ReserveE::SOLO;
        m_setup.m_type    = chosen->m_type;
        m_setup.m_soloist = chosen->m_seat;
        m_setup.m_duty    = chosen->m_duty;
        m_setup.m_shown   = chosen->m_seat == shown;
        // TSR 4.2.2: the Pflichtsolo's player leads; 4.3.1: in a Lustsolo the left of the dealer.
        m_setup.m_leader = chosen->m_duty ? chosen->m_seat : leftOfDealer();
    }
    else
    {
        m_setup.m_kind   = reserve == ReserveE::SILENT ? ReserveE::SILENT : ReserveE::HEALTHY;
        m_setup.m_leader = leftOfDealer();
    }
    m_moves.clear();
    m_game = rebuild( 0 );
}

Game Round::rebuild( size_t count ) const
{
    Game game = m_setup.m_kind == ReserveE::SOLO
                    ? Game::solo( m_rules, m_hands, m_setup.m_leader, m_setup.m_soloist, m_setup.m_type )
                    : Game( m_rules, m_hands, m_setup.m_leader, m_setup.m_kind == ReserveE::SILENT );
    for ( size_t i = 0; i < count && i < m_moves.size(); ++i )
    {
        const MoveT &m = m_moves[ i ];
        if ( m.m_call )
            game.call( m.m_player, m.m_level );
        else
            game.play( m.m_card );
    }
    return game;
}

bool Round::play( Card card )
{
    if ( !m_game )
        return false;
    const int player = m_game->toPlay();
    if ( !m_game->play( card ) )
        return false;
    MoveT m;
    m.m_player = player;
    m.m_card   = card;
    m_moves.push_back( m );
    return true;
}

bool Round::call( int player, CallE level )
{
    if ( !m_game || !m_game->call( player, level ) )
        return false;
    MoveT m;
    m.m_call   = true;
    m.m_player = player;
    m.m_level  = level;
    m_moves.push_back( m );
    return true;
}

void Round::botStep( std::uint64_t seed, int samples )
{
    if ( !m_game || m_game->isOver() )
        return;
    // The bot's announcements are recorded from the game's list of them.
    const size_t before = m_game->callEvents().size();
    const int who = characterAt( m_game->toPlay() );
    levelCalls( *m_game, m_level, seed, who );
    for ( size_t i = before; i < m_game->callEvents().size(); ++i )
    {
        MoveT m;
        m.m_call   = true;
        m.m_player = m_game->callEvents()[ i ].m_player;
        m.m_level  = m_game->callEvents()[ i ].m_level;
        m_moves.push_back( m );
    }
    play( levelCard( *m_game, m_level, seed, samples, who ) );
}

void Round::castFrom( std::uint64_t seed )
{
    Rng              rng( seed );
    std::vector<int> all( CharacterCount );
    for ( int i = 0; i < CharacterCount; ++i )
        all[ i ] = i;
    rng.shuffle( all );
    for ( int s = 0; s < PlayerCount - 1; ++s )
        m_cast[ s ] = all[ s ];
}

void Round::finish()
{
    if ( !m_game || !m_game->isOver() || m_written )
        return;
    if ( m_practice )
    {
        // A practice position is not written onto the list.
        m_written = true;
        return;
    }
    const ScoreT score = m_game->score();
    for ( int p = 0; p < PlayerCount; ++p )
        m_totals[ p ] += score.m_playerScores[ p ];
    ++m_games;
    if ( m_setup.m_duty )
        m_soloDone[ m_setup.m_soloist ] = true;
    // TSR 4.2.5: after a Pflichtsolo the same dealer deals again, after a forced one the next.
    m_dealAgain = m_setup.m_duty && !m_setup.m_shown;
    m_written   = true;
}

bool Round::undo()
{
    if ( !m_game || m_game->isOver() )
        return false;
    for ( size_t i = m_moves.size(); i-- > 0; )
        if ( !m_moves[ i ].m_call && m_moves[ i ].m_player == 0 )
        {
            m_moves.resize( i );
            m_game = rebuild( i );
            ++m_undos;
            return true;
        }
    return false;
}

bool Round::practiceFrom( int cards )
{
    if ( !m_game || cards < 0 )
        return false;
    int seen = 0;
    for ( size_t i = 0; i < m_moves.size(); ++i )
    {
        if ( m_moves[ i ].m_call )
            continue;
        if ( seen++ == cards )
        {
            m_moves.resize( i );
            m_game     = rebuild( i );
            m_practice = true;
            m_written  = false;
            m_undos    = 0;
            m_tips     = 0;
            return true;
        }
    }
    return false;
}

std::string Round::save() const
{
    std::ostringstream out;
    out << "round 1\n";
    out << "level " << m_level << "\ntournament " << m_tournament << "\ndealer " << m_dealer << "\ngames " << m_games
        << "\ndealagain " << m_dealAgain << "\nseed " << m_seed << "\nwritten " << m_written << "\nundos " << m_undos
        << "\ntips " << m_tips << "\npractice " << m_practice << "\ncast " << m_cast[ 0 ] << ' ' << m_cast[ 1 ] << ' '
        << m_cast[ 2 ] << "\n";
    if ( m_other.m_set )
        out << "other " << static_cast<int>( m_other.m_party ) << ' ' << m_other.m_augen << ' ' << m_other.m_points
            << "\n";
    out << "totals";
    for ( const int t : m_totals )
        out << ' ' << t;
    out << "\nsolodone";
    for ( const bool d : m_soloDone )
        out << ' ' << d;
    out << "\nrules " << m_rules.m_nines << ' ' << m_rules.m_secondTenBeatsFirst << ' ' << m_rules.m_specialPoints << ' '
        << m_rules.m_swines << ' ' << m_rules.m_swinesCovert << "\n";
    for ( int p = 0; p < PlayerCount; ++p )
    {
        out << "hand";
        for ( const Card &c : m_hands[ p ] )
            out << ' ' << code( c );
        out << "\n";
    }
    if ( m_game )
    {
        out << "setup " << static_cast<int>( m_setup.m_kind ) << ' ' << static_cast<int>( m_setup.m_type ) << ' '
            << m_setup.m_soloist << ' ' << m_setup.m_leader << ' ' << m_setup.m_duty << ' ' << m_setup.m_shown << "\n";
        out << "moves";
        for ( const MoveT &m : m_moves )
            if ( m.m_call )
                out << " a" << m.m_player << static_cast<int>( m.m_level );
            else
                out << " c" << code( m.m_card );
        out << "\n";
    }
    return out.str();
}

bool Round::load( const std::string &text )
{
    Round              r;
    std::istringstream in( text );
    std::string        line;
    int                hands = 0;
    bool               setup = false;
    bool               valid = false;
    while ( std::getline( in, line ) )
    {
        if ( !line.empty() && line.back() == '\r' )
            line.pop_back(); // a file saved with Windows line ends
        std::istringstream words( line );
        std::string        key;
        words >> key;
        int flag = 0;
        if ( key == "round" )
            valid = true;
        else if ( key == "level" )
            words >> r.m_level;
        else if ( key == "tournament" && ( words >> flag ) )
            r.m_tournament = flag != 0;
        else if ( key == "dealer" )
            words >> r.m_dealer;
        else if ( key == "games" )
            words >> r.m_games;
        else if ( key == "dealagain" && ( words >> flag ) )
            r.m_dealAgain = flag != 0;
        else if ( key == "seed" )
            words >> r.m_seed;
        else if ( key == "written" && ( words >> flag ) )
            r.m_written = flag != 0;
        else if ( key == "undos" )
            words >> r.m_undos;
        else if ( key == "tips" )
            words >> r.m_tips;
        else if ( key == "practice" && ( words >> flag ) )
            r.m_practice = flag != 0;
        else if ( key == "cast" )
        {
            for ( int &c : r.m_cast )
                if ( words >> c )
                    c = std::clamp( c, 0, CharacterCount - 1 );
        }
        else if ( key == "other" )
        {
            int party = 0;
            if ( words >> party >> r.m_other.m_augen >> r.m_other.m_points )
            {
                r.m_other.m_set   = true;
                r.m_other.m_party = party == 0 ? PartyE::RE : PartyE::KONTRA;
            }
        }
        else if ( key == "totals" )
        {
            for ( int &t : r.m_totals )
                words >> t;
        }
        else if ( key == "solodone" )
        {
            for ( bool &d : r.m_soloDone )
                if ( words >> flag )
                    d = flag != 0;
        }
        else if ( key == "rules" )
        {
            int v[ 5 ] = {};
            for ( int &x : v )
                words >> x;
            r.m_rules.m_nines               = v[ 0 ] != 0;
            r.m_rules.m_secondTenBeatsFirst = v[ 1 ] != 0;
            r.m_rules.m_specialPoints       = v[ 2 ] != 0;
            r.m_rules.m_swines              = v[ 3 ] != 0;
            r.m_rules.m_swinesCovert        = v[ 4 ] != 0;
        }
        else if ( key == "hand" && hands < PlayerCount )
        {
            std::string rest;
            std::getline( words, rest );
            r.m_hands[ hands++ ] = parseCards( rest );
        }
        else if ( key == "setup" )
        {
            int kind = 0, type = 0, duty = 0, shown = 0;
            words >> kind >> type >> r.m_setup.m_soloist >> r.m_setup.m_leader >> duty >> shown;
            r.m_setup.m_kind  = static_cast<ReserveE>( std::clamp( kind, 0, 2 ) );
            r.m_setup.m_type  = static_cast<GameTypeE>( type );
            r.m_setup.m_duty  = duty != 0;
            r.m_setup.m_shown = shown != 0;
            setup             = true;
        }
        else if ( key == "moves" )
        {
            std::string word;
            while ( words >> word )
            {
                MoveT m;
                if ( word.size() == 3 && word[ 0 ] == 'a' )
                {
                    m.m_call   = true;
                    m.m_player = word[ 1 ] - '0';
                    m.m_level  = static_cast<CallE>( word[ 2 ] - '0' );
                }
                else if ( word.size() == 3 && word[ 0 ] == 'c' )
                {
                    const std::optional<Card> card = parseCard( word.substr( 1 ) );
                    if ( !card )
                        return false;
                    m.m_card = *card;
                }
                else
                    return false;
                r.m_moves.push_back( m );
            }
        }
    }
    if ( !valid || hands != PlayerCount || r.m_level < 0 || r.m_level >= LevelCount || r.m_dealer < 0 ||
         r.m_dealer >= PlayerCount )
        return false;
    for ( const auto &h : r.m_hands )
        if ( static_cast<int>( h.size() ) != r.m_rules.handSize() )
            return false;
    if ( setup )
    {
        // Replay the moves; one that does not fit makes the text unreadable.
        Game game = r.rebuild( 0 );
        for ( MoveT &m : r.m_moves )
            if ( m.m_call ? !game.call( m.m_player, m.m_level ) : ( m.m_player = game.toPlay(), !game.play( m.m_card ) ) )
                return false;
        r.m_game = game;
    }
    *this = r;
    return true;
}

} // namespace doko
